"""A standalone Flask exercise. No Bookstore data is opened."""
from flask import Flask, request

app = Flask(__name__)


@app.get("/")
def home():
    return '<a href="/square?x=5">Try 5 squared</a>'


@app.get("/square")
def square():
    x = request.args.get("x", type=int)
    if x is None or abs(x) > 1_000_000:
        return {"error": "Expected an integer x between -1000000 and 1000000"}, 400
    return {"x": x, "result": x * x}


if __name__ == "__main__":
    app.run(host="127.0.0.1", port=5000, debug=False)
