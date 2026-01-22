import os
from dataclasses import dataclass
from dotenv import load_dotenv, find_dotenv


@dataclass(frozen=True)
class AIConfig:
    api_key: str
    base_url: str | None
    model: str
    timeout_s: float

    @staticmethod
    def from_env() -> "AIConfig":
        # Find and load .env from current working dir upward
        env_path = find_dotenv(usecwd=True)
        if env_path:
            load_dotenv(env_path, override=False)

        api_key = os.getenv("OPENAI_API_KEY", "").strip()
        if not api_key:
            raise RuntimeError("OPENAI_API_KEY is not set")

        base_url = os.getenv("OPENAI_BASE_URL", "").strip() or None
        model = os.getenv("OPENAI_MODEL", "gpt-4o-mini").strip()
        timeout_s = float(os.getenv("OPENAI_TIMEOUT_S", "60"))

        return AIConfig(
            api_key=api_key,
            base_url=base_url,
            model=model,
            timeout_s=timeout_s,
        )
