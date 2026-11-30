"""Read the QA sheets through Feishu's official API."""
from __future__ import annotations

from datetime import datetime, timezone
import json
import os
from pathlib import Path
import re
from urllib.error import HTTPError, URLError
from urllib.parse import urlencode
from urllib.request import HTTPRedirectHandler, Request, build_opener

import qa
from sheet_source import SHEET_ID


ORIGIN = "https://open.feishu.cn"
LIMIT_BYTES = 8 * 1024 * 1024


class NoRedirect(HTTPRedirectHandler):
    def redirect_request(self, req, fp, code, msg, headers, newurl):
        return None


def request_json(operation: str, path: str, *, token: str = "", body: dict | None = None) -> dict:
    headers = {"Accept": "application/json"}
    if token:
        headers["Authorization"] = "Bearer " + token
    payload = None
    if body is not None:
        headers["Content-Type"] = "application/json; charset=utf-8"
        payload = json.dumps(body).encode("utf-8")
    try:
        request = Request(ORIGIN + path, data=payload, headers=headers)
        with build_opener(NoRedirect()).open(request, timeout=15) as response:
            data = response.read(LIMIT_BYTES + 1)
    except HTTPError as error:
        raise ValueError(f"飞书{operation}失败 · HTTP {error.code}") from None
    except (URLError, TimeoutError) as error:
        raise ValueError(f"飞书{operation}失败 · {type(error).__name__}") from None
    if len(data) > LIMIT_BYTES:
        raise ValueError(f"飞书{operation}响应超过本地用例快照大小限制")
    try:
        response = json.loads(data)
    except (ValueError, UnicodeError):
        raise ValueError(f"飞书{operation}返回无效 JSON") from None
    if not isinstance(response, dict) or response.get("code") != 0:
        code = response.get("code") if isinstance(response, dict) else None
        raise ValueError(f"飞书{operation}失败 · API 状态码 {code if type(code) is int else '未知'}")
    return response


def read_api(config_path: Path) -> dict:
    config = qa.load_json(config_path)
    if (not isinstance(config, dict) or set(config) != {"schema_version", "spreadsheet_token", "sheet_ids"}
            or config["schema_version"] != 1):
        raise ValueError("飞书配置需要 schema_version、spreadsheet_token 和 sheet_ids")
    document, ids = config["spreadsheet_token"], config["sheet_ids"]
    if (not isinstance(document, str) or not re.fullmatch(r"[A-Za-z0-9]{1,128}", document)
            or not isinstance(ids, list) or not ids or any(not isinstance(x, str) or not SHEET_ID.fullmatch(x) for x in ids)
            or len(set(ids)) != len(ids)):
        raise ValueError("飞书表格标识或 Sheet ID 无效")

    token = os.environ.get("ORCA_QA_FEISHU_ACCESS_TOKEN", "").strip()
    if not token:
        app_id = os.environ.get("ORCA_QA_FEISHU_APP_ID", "").strip()
        secret = os.environ.get("ORCA_QA_FEISHU_APP_SECRET", "").strip()
        if not (app_id and secret):
            raise ValueError("缺少飞书读取授权 · 配置 ORCA_QA_FEISHU_ACCESS_TOKEN 或应用凭据")
        auth = request_json("应用鉴权", "/open-apis/auth/v3/tenant_access_token/internal",
                            body={"app_id": app_id, "app_secret": secret})
        token = auth.get("tenant_access_token")
    if not isinstance(token, str) or not re.fullmatch(r"[!-~]+", token):
        raise ValueError("飞书访问凭证格式无效")

    sheets_response = request_json("工作表查询", f"/open-apis/sheets/v3/spreadsheets/{document}/sheets/query", token=token)
    entries = sheets_response["data"]["sheets"]
    requested = {entry["sheet_id"]: entry for entry in entries if entry.get("sheet_id") in ids}
    if requested.keys() != set(ids):
        raise ValueError("飞书表格中有指定 Sheet 不可读取")
    ranges = []
    for sheet_id in ids:
        row_count = requested[sheet_id].get("grid_properties", {}).get("row_count")
        if type(row_count) is not int or row_count < 1:
            raise ValueError(f"飞书 Sheet {sheet_id} 缺少网格行数")
        ranges.append(f"{sheet_id}!A1:J{row_count}")
    query = urlencode({"ranges": ",".join(ranges), "valueRenderOption": "ToString"})
    values = request_json("用例批量读取", f"/open-apis/sheets/v2/spreadsheets/{document}/values_batch_get?{query}", token=token)["data"]
    by_sheet = {}
    for result in values["valueRanges"]:
        range_name = result["range"]
        sheet_id, _, coordinates = range_name.partition("!")
        if sheet_id not in requested or sheet_id in by_sheet or coordinates.split(":")[0] != "A1":
            raise ValueError("飞书返回的用例读取范围与配置不一致")
        by_sheet[sheet_id] = result.get("values") or []
    if by_sheet.keys() != set(ids):
        raise ValueError("飞书用例批量读取的结果缺少指定 Sheet")
    source = {"kind": "feishu-api", "captured_at": datetime.now(timezone.utc).isoformat()}
    if type(values.get("revision")) is int:
        source["revision"] = values["revision"]
    return {"schema_version": 1, "source": source,
            "sheets": [{"id": sheet_id, "name": requested[sheet_id]["title"], "rows": by_sheet[sheet_id]}
                       for sheet_id in ids]}
