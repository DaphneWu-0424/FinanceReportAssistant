import json
import streamlit as st
from ledger_client import LedgerClient, RpcConfig
from ai_layer.client import AIClient
from ai_layer.config import AIConfig
import os
from pathlib import Path
from dotenv import load_dotenv

load_dotenv(Path(__file__).resolve().parent / ".env", override=False)

PROJECT_ROOT = Path(__file__).resolve().parents[1]
EXE_PATH = PROJECT_ROOT / "build" / "cpp_core" / "finance_app.exe"
st.set_page_config(page_title="Personal Finance Ledger", layout="wide")


def get_ai() -> AIClient:
    if "ai" not in st.session_state:
        st.session_state.ai = AIClient(AIConfig.from_env())
    return st.session_state.ai


def get_client() -> LedgerClient:
    if "client" not in st.session_state:
        cfg = RpcConfig(
            exe_path=str(EXE_PATH),
            workdir=str(PROJECT_ROOT),  # run from project root so ./data is correct
            encoding="utf-8",
        )
        st.session_state.client = LedgerClient(cfg)
    return st.session_state.client


def rpc(line: str):
    client = get_client()
    raw = client.request(line)
    try:
        return json.loads(raw)
    except Exception:
        return {"ok": False, "error": "Non-JSON response", "raw": raw}


st.title("Personal Finance Ledger")

page = st.sidebar.radio("Pages", ["Add Record", "Records", "Report & Budget", "AI Assistant"])
st.sidebar.divider()
st.sidebar.subheader("Debug")

# 1) 关闭 RPC 进程（测试退出/析构是否会写入CSV）
if st.sidebar.button("Close RPC process (test)"):
    get_client().close()
    st.sidebar.success("RPC process closed.")

# 2) 查询 C++ 当前工作目录 / 真实写入路径（需要你 C++ 支持 debug-path 命令）
if st.sidebar.button("Show C++ paths (debug-path)"):
    try:
        res = rpc("debug-path")
        st.sidebar.write("C++ path info:")
        st.sidebar.json(res)
    except Exception as e:
        st.sidebar.error(f"debug-path failed: {e}")
# ---------------- Add Record ----------------
if page == "Add Record":
    st.subheader("Add a new record")
    col1, col2, col3 = st.columns(3)

    with col1:
        date = st.text_input("Date (YYYY-MM-DD)", value="2025-12-14")
    with col2:
        rtype = st.selectbox("Type", ["expense", "income"])
    with col3:
        amount = st.number_input("Amount", min_value=0.0, value=120.0, step=1.0)

    col4, col5 = st.columns(2)
    with col4:
        category = st.text_input("Category", value="Food")
    with col5:
        note = st.text_input("Note", value="Haidilao dinner")

    if st.button("Submit", type="primary"):
        payload = {
            "date": date,
            "type": rtype,
            "amount": amount,
            "category": category,
            "note": note,
        }
        line = "add-record " + json.dumps(payload, ensure_ascii=False)
        res = rpc(line)

        if res.get("ok") is True:
            st.success(f"Added successfully. ID = {res.get('id')}")
        else:
            st.error(res.get("error", "Unknown error"))
            st.json(res)

    st.divider()
    st.caption("Tip: this page calls C++ core via --rpc (stdin/stdout). No CLI JSON quoting issues.")

# ---------------- Records ----------------
elif page == "Records":
    st.subheader("Records list")

    colA, colB = st.columns(2)
    with colA:
        y = st.number_input("Year", min_value=2000, max_value=2100, value=2025, step=1)
    with colB:
        m = st.number_input("Month", min_value=1, max_value=12, value=12, step=1)

    colC, colD = st.columns([1, 2])
    with colC:
        if st.button("Load records"):
            # you said list-records is supported
            res = rpc(f"list-records {int(y)} {int(m)}")
            st.session_state.last_records_res = res

    if "last_records_res" in st.session_state:
        res = st.session_state.last_records_res
        if res.get("ok") is False and "records" not in res:
            st.error(res.get("error", "Failed to load records"))
            st.json(res)
        else:
            # accept either {"records":[...]} or {"ok":true,"records":[...]}
            records = res.get("records", [])
            if not records:
                st.info("No records found.")
            else:
                st.dataframe(records, use_container_width=True)

                st.divider()
                st.subheader("Delete by ID")
                del_id = st.number_input("Record ID", min_value=1, value=1, step=1)
                if st.button("Delete"):
                    dres = rpc(f"delete-record {int(del_id)}")
                    if dres.get("ok") is True:
                        st.success("Deleted.")
                        # refresh
                        st.session_state.last_records_res = rpc(f"list-records {int(y)} {int(m)}")
                    else:
                        st.error(dres.get("error", "Delete failed"))
                        st.json(dres)

elif page == "AI Assistant":
    st.subheader("AI Assistant")

    tab1, tab2 = st.tabs(["Natural language → JSON", "Monthly insights"])

    # ---------- Tab 1 ----------
    with tab1:
        st.write("Input one sentence, AI converts it into a ledger JSON record.")
        user_text = st.text_area("Describe a transaction", value="Dec 14, Haidilao dinner 120 RMB", height=120)

        if st.button("Parse", key="ai_parse_btn"):
            ai = get_ai()
            try:
                draft = ai.nl_to_record(user_text)
                st.session_state.ai_draft = draft.model_dump()
            except Exception as e:
                st.error(f"AI parse failed: {e}")

        if "ai_draft" in st.session_state:
            st.success("Parsed!")
            st.json(st.session_state.ai_draft)

            if st.button("Submit this record to ledger", key="ai_submit_btn"):
                line = "add-record " + json.dumps(st.session_state.ai_draft, ensure_ascii=False)
                res = rpc(line)
                if res.get("ok") is True:
                    st.success(f"Added successfully. ID = {res.get('id')}")
                    del st.session_state.ai_draft
                else:
                    st.error(res.get("error", "Unknown error"))
                    st.json(res)

    # ---------- Tab 2 ----------
    with tab2:
        st.write("Generate monthly suggestions based on records/report/budget_status.")
        colA, colB = st.columns(2)
        with colA:
            y = st.number_input("Year", min_value=2000, max_value=2100, value=2025, step=1, key="ai_y")
        with colB:
            m = st.number_input("Month", min_value=1, max_value=12, value=12, step=1, key="ai_m")

        if st.button("Generate insights", key="ai_insights_btn"):
            records = rpc(f"list-records {int(y)} {int(m)}").get("records", [])
            report = rpc(f"monthly-report {int(y)} {int(m)}")
            budget_status = rpc(f"budget-status {int(y)} {int(m)}")

            context = {"records": records, "report": report, "budget_status": budget_status}
            ai = get_ai()
            month = f"{int(y):04d}-{int(m):02d}"

            try:
                advice = ai.month_advice(month, context)
                st.session_state.ai_advice = advice.model_dump()
            except Exception as e:
                st.error(f"AI advice failed: {e}")

        if "ai_advice" in st.session_state:
            st.success("Done")
            st.json(st.session_state.ai_advice)

# ---------------- Report & Budget ----------------
else:
    st.subheader("Monthly report & budget")
    col1, col2, col3 = st.columns(3)
    with col1:
        y = st.number_input("Year", min_value=2000, max_value=2100, value=2025, step=1, key="rep_y")
    with col2:
        m = st.number_input("Month", min_value=1, max_value=12, value=12, step=1, key="rep_m")
    with col3:
        if st.button("Load report", type="primary"):
            st.session_state.report = rpc(f"monthly-report {int(y)} {int(m)}")
            st.session_state.stats = rpc(f"category-stats {int(y)} {int(m)}")
            st.session_state.budget_status = rpc(f"budget-status {int(y)} {int(m)}")

    if "report" in st.session_state:
        report = st.session_state.report
        if report.get("ok") is False:
            st.error(report.get("error", "Report failed"))
            st.json(report)
        else:
            c1, c2, c3 = st.columns(3)
            c1.metric("Total Income", report.get("totalIncome", 0))
            c2.metric("Total Expense", report.get("totalExpense", 0))
            c3.metric("Balance", report.get("balance", 0))

            st.divider()
            st.subheader("Expense by category")
            # monthly-report already includes expenseByCategory; use it first
            by_cat = report.get("expenseByCategory", [])
            if by_cat:
                st.dataframe(by_cat, use_container_width=True)
            else:
                st.info("No expense categories.")

    st.divider()
    st.subheader("Set monthly budget (expense)")
    bcol1, bcol2 = st.columns([1, 2])
    with bcol1:
        budget_amt = st.number_input("Budget amount", min_value=0.0, value=3000.0, step=50.0)
    if st.button("Set budget"):
        sres = rpc(f"set-budget {int(st.session_state.rep_y)} {int(st.session_state.rep_m)} {float(budget_amt)}")
        if sres.get("ok") is True:
            st.success("Budget set.")
            st.session_state.budget_status = rpc(f"budget-status {int(st.session_state.rep_y)} {int(st.session_state.rep_m)}")
        else:
            st.error(sres.get("error", "Failed to set budget"))
            st.json(sres)

    if "budget_status" in st.session_state:
        bs = st.session_state.budget_status
        if bs.get("ok") is False:
            st.warning("Budget status unavailable.")
            st.json(bs)
        else:
            # accept any shape; display as JSON so it adapts to your fields
            st.subheader("Budget status")
            st.json(bs)
