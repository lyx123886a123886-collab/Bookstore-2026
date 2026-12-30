"""Run with python gui/test_gui.py PATH_TO_CODE. Only temporary data is used."""
import sys
from tempfile import TemporaryDirectory
from app import Bookstore, create_app

with TemporaryDirectory() as folder, Bookstore(sys.argv[1], folder) as db:
    client = create_app(db).test_client()
    assert client.get("/").status_code == 200
    def call(path, body=None, status=200):
        url = "/api/" + path
        r = client.get(url) if body is None else client.post(url, json=body)
        print(path, r.status_code)
        assert r.status_code == status, r.data
        return r.json
    assert call("state")["privilege"] == 0
    call("register", dict(user="reader", password="aaa", username="reader"))
    call("login", dict(user="root", password="sjtu"))
    call("useradd", dict(user="staff", password="aaa", privilege="3", username="staff"))
    call("select", dict(isbn="A1"))
    call("modify", dict(name="Graph",author="Ada",keyword="cs|math",price="12.50"))
    call("import", dict(quantity="5", cost="30"))
    call("login", dict(user="reader"))
    call("select", dict(isbn="B"),422)
    assert call("buy", dict(isbn="A1",quantity="2"))["total"]=="25.00"
    assert call("logout", {})["state"]["selected"]=="A1"
    assert call("books?keyword=cs")["books"][0]["quantity"]==3
    assert call("finance")["finance"]==dict(income="25.00",expense="30.00")
    call("reports/finance")
    call("reports/employee")
    call("passwd",dict(user="staff",password="bbb"))
    call("delete",dict(user="staff"))
    assert "sjtu" not in str(call("log")["lines"])
    call("quit",{})
