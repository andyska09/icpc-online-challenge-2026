# /// script
# dependencies = ["playwright==1.66.0"]
# ///
"""Read the latest Codeforces 2291 result. Leave the dedicated Chrome window open after login.

uv run tools/results.py login    Open Chrome for manual sign-in.
uv run tools/results.py          Save all 25 tests in scratch/runs/codeforces/.
"""
import re
import subprocess
import sys
import time
from pathlib import Path

from playwright.sync_api import Error, sync_playwright

RUNS = Path(__file__).resolve().parents[1] / "scratch/runs/codeforces"
PROFILE = RUNS / "chrome"
CONTEST = "https://codeforces.com/contest/2291"
PENDING = {None, "SUBMITTED", "TESTING"}


def report(page):
    page.goto(CONTEST + "/my?locale=en")
    user = page.locator('#header a[href*="/profile/"]').first
    if not user.is_visible():
        sys.exit("Sign in to Codeforces in the dedicated Chrome window first.")
    handle = user.get_attribute("href").split("/")[-1]
    row = page.locator("tr[data-submission-id]").first
    sid = int(row.get_attribute("data-submission-id"))
    url = f"{CONTEST}/submission/{sid}"
    print(url, flush=True)
    while True:
        response = page.request.get(
            "https://codeforces.com/api/contest.status", params={"contestId": 2291, "handle": handle, "count": 1}
        )
        items = response.json().get("result") if response.ok else None
        if not items or items[0]["id"] != sid:
            sys.exit("Cannot confirm the latest submission against My Submissions.")
        if items[0].get("verdict") not in PENDING:
            break
        time.sleep(15)
    print(items[0]["verdict"], items[0].get("points", ""))
    page.goto(url + "?locale=en")
    rows = re.findall(r"^\s*(#\d+: [^\n]+)", page.locator("body").inner_text(), re.M)
    if [row.split(":")[0] for row in rows] != [f"#{i}" for i in range(1, 26)]:
        sys.exit("Could not read all 25 tests. Check the linked result.")
    path = RUNS / f"judge_{sid}.txt"
    path.write_text("\n".join(rows) + "\n")
    print(path)


def main():
    args = sys.argv[1:]
    RUNS.mkdir(mode=0o700, parents=True, exist_ok=True)
    if args == ["login"]:
        subprocess.run(["open", "-na", "Google Chrome", "--args", f"--user-data-dir={PROFILE}",
                        "--remote-debugging-port=0", CONTEST + "/my?locale=en"], check=True)
        return
    if args:
        sys.exit(__doc__)
    port, endpoint = (PROFILE / "DevToolsActivePort").read_text().splitlines()
    with sync_playwright() as pw:
        browser = pw.chromium.connect_over_cdp(f"ws://127.0.0.1:{port}{endpoint}")
        page = browser.contexts[0].new_page()
        try:
            report(page)
        finally:
            page.close()


if __name__ == "__main__":
    try:
        main()
    except (Error, OSError, ValueError) as error:
        sys.exit(f"{error}\nCheck the dedicated Chrome window or run uv run tools/results.py login.")
