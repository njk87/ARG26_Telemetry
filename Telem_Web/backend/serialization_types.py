from dataclasses import dataclass, field
from marshmallow import Schema, fields, post_load

@dataclass
class TelemInfo:
    telem_type: str = ""
    timestamp: float = 0.0 # Time from car start
    value: list[float] = field(default_factory=list)

class TelemInfoSchema(Schema):
    telem_type = fields.Str()
    timestamp = fields.Float()
    value = fields.List(fields.Float())

    @post_load
    def make_telem_info(self, data, **kwargs):
        return TelemInfo(**data)

telemInfoSchema = TelemInfoSchema()