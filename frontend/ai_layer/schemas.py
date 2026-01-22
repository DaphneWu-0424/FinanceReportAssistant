from pydantic import BaseModel, Field


class RecordDraft(BaseModel):
    date: str = Field(..., description="YYYY-MM-DD")
    type: str = Field(..., description="expense or income")
    amount: float = Field(..., ge=0)
    category: str = Field(..., description="Free text category, e.g. Food/Transport")
    note: str = Field("", description="Free text note")


class Advice(BaseModel):
    headline: str
    summary: str
    highlights: list[str] = []
    risks: list[str] = []
    suggestions: list[str] = []
