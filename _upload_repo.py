# -*- coding: utf-8 -*-
"""把 P4-CAN 离车泊入半成品源码打包推上 GitHub（Git Data API，无需本机 git）。"""
import base64, json, os, sys, urllib.error, urllib.request

ROOT = r"D:\p4build\github_awaypark_src"
TOKEN = open(os.path.join(ROOT, ".gh_token")).read().strip()
OWNER = "ldchenzee"
REPO = "P4CAN-AwayPark"
DESC = "P4-CAN 离车泊入（半成品源码 / ESP32-P4 / Model Y HW4）。存在多个已知 BUG，泊车完成后无法清除改写状态、车机不自动落锁，仅供研究完善。"
API = "https://api.github.com"
SKIP = {".gh_token", ".device.json", "_gh_login.py"}

def call(method, path, payload=None):
    url = API + path
    data = json.dumps(payload).encode() if payload is not None else None
    req = urllib.request.Request(url, data=data, method=method, headers={
        "Authorization": "token " + TOKEN,
        "Accept": "application/vnd.github+json",
        "User-Agent": "p4can-uploader",
        "Content-Type": "application/json",
    })
    try:
        with urllib.request.urlopen(req, timeout=120) as r:
            body = r.read().decode()
            return r.status, (json.loads(body) if body else {})
    except urllib.error.HTTPError as e:
        body = e.read().decode()
        try:
            return e.code, json.loads(body)
        except Exception:
            return e.code, {"raw": body}

def main():
    st, info = call("GET", f"/repos/{OWNER}/{REPO}")
    if st == 200:
        print("REPO_EXISTS " + info["html_url"])
    else:
        st, info = call("POST", "/user/repos", {
            "name": REPO, "description": DESC, "private": False,
            "has_issues": True, "has_wiki": False, "auto_init": False,
        })
        if st not in (200, 201):
            print("CREATE_FAILED", st, info)
            sys.exit(1)
        print("REPO_CREATED " + info["html_url"])

    # 空仓库不接受 git/blob，先用 Contents API 落一个初始 commit 当基座
    st, ref0 = call("GET", f"/repos/{OWNER}/{REPO}/git/ref/heads/main")
    parents = []
    if st != 200:
        raw = open(os.path.join(ROOT, "README.md"), "rb").read()
        st2, init = call("PUT", f"/repos/{OWNER}/{REPO}/contents/README.md", {
            "message": "init", "content": base64.b64encode(raw).decode()})
        if st2 not in (200, 201):
            print("INIT_FAILED", st2, init)
            sys.exit(1)
        parents = [init["commit"]["sha"]]
        print("INIT_COMMIT " + init["commit"]["sha"][:10])
    else:
        parents = [ref0["object"]["sha"]]
        print("BASE_COMMIT " + parents[0][:10])

    files = []
    for dirpath, _, names in os.walk(ROOT):
        for n in names:
            if n in SKIP:
                continue
            full = os.path.join(dirpath, n)
            rel = os.path.relpath(full, ROOT).replace("\\", "/")
            files.append((rel, full))
    files.sort()

    entries = []
    for rel, full in files:
        raw = open(full, "rb").read()
        st, blob = call("POST", f"/repos/{OWNER}/{REPO}/git/blobs", {
            "content": base64.b64encode(raw).decode(), "encoding": "base64"})
        if st not in (200, 201):
            print("BLOB_FAILED", rel, st, blob)
            sys.exit(1)
        entries.append({"path": rel, "mode": "100644", "type": "blob", "sha": blob["sha"]})
        print("BLOB_OK", rel, len(raw))

    st, tree = call("POST", f"/repos/{OWNER}/{REPO}/git/trees", {"tree": entries})
    if st not in (200, 201):
        print("TREE_FAILED", st, tree)
        sys.exit(1)

    msg = ("离车泊入半成品源码：含独立模块、宿主改动片段与宿主原文件\n\n"
           "注意：这是半成品，存在多个已知 BUG，泊车完成后无法清除改写状态、车机不自动落锁。\n"
           "仅供研究，请勿直接装车。")
    st, commit = call("POST", f"/repos/{OWNER}/{REPO}/git/commits",
                      {"message": msg, "tree": tree["sha"], "parents": parents})
    if st not in (200, 201):
        print("COMMIT_FAILED", st, commit)
        sys.exit(1)

    st, ref = call("PATCH", f"/repos/{OWNER}/{REPO}/git/refs/heads/main",
                   {"sha": commit["sha"], "force": True})
    if st not in (200, 201):
        print("REF_FAILED", st, ref)
        sys.exit(1)
    print("PUSHED " + commit["sha"][:10])
    print("URL " + f"https://github.com/{OWNER}/{REPO}")
    print("FILES " + str(len(entries)))

if __name__ == "__main__":
    main()