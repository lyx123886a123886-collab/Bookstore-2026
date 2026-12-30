"""Single-session local API. Run with python gui/app.py PATH_TO_CODE."""
import argparse
from pathlib import Path
import re
import threading

from flask import Flask, jsonify, request, send_from_directory
from werkzeug.exceptions import BadRequest, HTTPException
from bookstore import Bookstore


def field(name, value):
    if type(value) is int and name in {"quantity", "privilege", "count", "cost", "price"}:
        value = str(value)
    limit = {"isbn": 20, "name": 60, "author": 60, "keyword": 60,
             "quantity": 10, "count": 10, "cost": 13, "price": 13}.get(name, 30)
    if not isinstance(value, str) or not 1 <= len(value) <= limit or not re.fullmatch(r"[!-~]+", value):
        raise BadRequest(f"Invalid {name}")
    if name in {"user", "password", "current"} and not re.fullmatch(r"[A-Za-z0-9_]+", value):
        raise BadRequest(f"Invalid {name}")
    if name in {"quantity", "count"}:
        if not value.isdigit() or not (int(name == "quantity") <= int(value) <= 2147483647):
            raise BadRequest(f"Invalid {name}")
    if name in {"cost", "price"} and not re.fullmatch(r"[0-9]+(?:\.[0-9]{1,2})?", value):
        raise BadRequest(f"Invalid {name}")
    if name == "privilege" and value not in {"1", "3", "7"}:
        raise BadRequest("Invalid privilege")
    if name in {"name", "author", "keyword"} and '"' in value:
        raise BadRequest(f"Invalid {name}")
    return value


def options(data):
    allowed = {"isbn", "name", "author", "keyword", "price"}
    if not data or data.keys() - allowed:
        raise BadRequest("Invalid book fields")
    result = []
    for name, raw in data.items():
        value = field(name, raw)
        if name in {"name", "author", "keyword"}:
            value = f'"{value}"'
        result.append(f"-{'ISBN' if name == 'isbn' else name}={value}")
    return " ".join(result)


def create_app(db):
    app = Flask(__name__, static_folder=None)
    app.config.update(MAX_CONTENT_LENGTH=8192, TRUSTED_HOSTS=["127.0.0.1", "localhost"])
    gate = threading.Lock()

    @app.before_request
    def local_only():
        if request.headers.get("Sec-Fetch-Site") == "cross-site":
            return {"error": "Cross-site request"}, 403
        if request.headers.get("Origin") not in (None, request.host_url.rstrip("/")):
            return {"error": "Unexpected origin"}, 403

    @app.after_request
    def no_store(response):
        response.headers["Cache-Control"] = "no-store"
        return response

    @app.errorhandler(HTTPException)
    def http_error(error):
        return {"error": error.description}, error.code

    @app.errorhandler(RuntimeError)
    def unavailable(error):
        return {"error": "Bookstore unavailable"}, 503

    def state():
        user, privilege, isbn = db.execute("__state__")[0].split("\t")
        return dict(user=user, privilege=int(privilege), selected=isbn)

    def run(command, output=None):
        # Keep the result and its session snapshot together across HTTP threads.
        with gate:
            lines = db.execute(command)
            if lines == ["Invalid"]:
                return {"error": "Invalid", "state": state()}, 422
            result = {"state": state()}
            if output == "books":
                books = []
                for line in lines:
                    if line:
                        isbn, name, author, keyword, price, quantity = line.split("\t")
                        books.append(dict(isbn=isbn, name=name, author=author, keyword=keyword,
                                          price=price, quantity=int(quantity)))
                result["books"] = books
            elif output == "total":
                result["total"] = lines[0]
            elif output == "finance":
                parts = lines[0].split()
                result["finance"] = dict(income=parts[1], expense=parts[3]) if parts else None
            elif output == "lines":
                # Older CLI records can contain credentials.
                result["lines"] = [re.sub(r"^(\s*(?:\[\S+\] )?(?:su|register|passwd|useradd) \S+) .*$",
                                          r"\1 [redacted]", line) for line in lines]
            return jsonify(result)

    @app.get("/")
    def index():
        return send_from_directory(app.root_path, "index.html")

    @app.get("/api/state")
    def session():
        with gate:
            return state()

    @app.get("/api/books")
    def books():
        args = request.args
        if len(list(args.items(multi=True))) > 1 or "price" in args:
            raise BadRequest("Expected at most one book filter")
        return run("show " + options(args.to_dict()) if args else "show", "books")

    @app.get("/api/finance")
    def finance():
        args = request.args
        if set(args) - {"count"} or len(args.getlist("count")) > 1:
            raise BadRequest("Invalid count")
        return run("show finance " + field("count", args["count"]) if args else "show finance", "finance")

    @app.get("/api/log")
    def log():
        return run("log", "lines")

    @app.get("/api/reports/<kind>")
    def report(kind):
        if kind not in ("finance", "employee"):
            raise BadRequest("Unknown report")
        return run("report " + kind, "lines")

    # A trailing ? marks an optional argument in the C++ command grammar.
    actions = {
        "login": ("su", "user password?"),
        "logout": ("logout", ""),
        "register": ("register", "user password username"),
        "passwd": ("passwd", "user current? password"),
        "useradd": ("useradd", "user password privilege username"),
        "delete": ("delete", "user"),
        "select": ("select", "isbn"),
        "buy": ("buy", "isbn quantity"),
        "import": ("import", "quantity cost"),
    }

    @app.post("/api/<action>")
    def change(action):
        data = request.get_json()
        if not isinstance(data, dict):
            raise BadRequest("Expected a JSON object")
        if action == "modify":
            return run("modify " + options(data))
        if action in ("quit", "exit") and not data:
            with gate:
                db.close()
            return {"closed": True}
        if action not in actions:
            raise BadRequest("Unknown action")
        command, spec = actions[action]
        args = [command]
        for token in spec.split():
            name = token.rstrip("?")
            if name in data or not token.endswith("?"):
                args.append(field(name, data.pop(name, None)))
        if data:
            raise BadRequest("Unexpected fields")
        return run(" ".join(args), "total" if action == "buy" else None)

    return app


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("executable", type=Path)
    parser.add_argument("--data", type=Path, default=Path(__file__).parent / "data")
    args = parser.parse_args()
    with Bookstore(args.executable, args.data) as bookstore:
        create_app(bookstore).run(host="127.0.0.1", port=5000, use_reloader=False)
