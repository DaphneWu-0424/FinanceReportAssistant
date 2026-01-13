import json
from datetime import date as dt_date
from openai import OpenAI

from .config import AIConfig
from .schemas import RecordDraft, Advice
from .prompts import RECORD_SYSTEM, ADVICE_SYSTEM


class AIClient:
    def __init__(self, cfg: AIConfig | None = None):
        self.cfg = cfg or AIConfig.from_env()
        self.client = OpenAI(
            api_key=self.cfg.api_key,
            base_url=self.cfg.base_url,   # optional; can be omitted for OpenAI
            timeout=self.cfg.timeout_s,
        )

    def nl_to_record(self, natural_language: str, today: str | None = None) -> RecordDraft:
        if not today:
            today = dt_date.today().isoformat()

        user_payload = {"today": today, "text": natural_language}

        completion = self.client.chat.completions.create(
            model=self.cfg.model,
            messages=[
                {"role": "system", "content": RECORD_SYSTEM},
                {"role": "user", "content": json.dumps(user_payload, ensure_ascii=False)},
            ],
            response_format={"type": "json_object"},
        )

        text = completion.choices[0].message.content or "{}"
        data = json.loads(text)
        return RecordDraft.model_validate(data)

    def month_advice(self, month: str, context: dict) -> Advice:
        user_payload = {"month": month, "context": context}

        completion = self.client.chat.completions.create(
            model=self.cfg.model,
            messages=[
                {"role": "system", "content": ADVICE_SYSTEM},
                {"role": "user", "content": json.dumps(user_payload, ensure_ascii=False)},
            ],
            response_format={"type": "json_object"},
        )

        text = completion.choices[0].message.content or "{}"
        data = json.loads(text)
        return Advice.model_validate(data)
