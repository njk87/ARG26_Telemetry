from flask import Flask, Response, jsonify, request, send_from_directory
from flask_cors import CORS
from dataclasses import dataclass, field
import threading
import json
from serialization_types import TelemInfo, telemInfoSchema

app = Flask(__name__)
CORS(app)


@dataclass
class Data:
    position: list[TelemInfo] = field(default_factory=list)
    velocity: list[TelemInfo] = field(default_factory=list)
    acceleration: list[TelemInfo] = field(default_factory=list)
    state: list[TelemInfo] = field(default_factory=list)
    bms_fault_code: list[TelemInfo] = field(default_factory=list)
    pack_voltage: list[TelemInfo] = field(default_factory=list)
    max_cell_temp: list[TelemInfo] = field(default_factory=list)
    cell_voltages: list[TelemInfo] = field(default_factory=list)
    fr_motor_temp: list[TelemInfo] = field(default_factory=list)
    fl_motor_temp: list[TelemInfo] = field(default_factory=list)
    rr_motor_temp: list[TelemInfo] = field(default_factory=list)
    rl_motor_temp: list[TelemInfo] = field(default_factory=list)
    fr_inv_temp: list[TelemInfo] = field(default_factory=list)
    fl_inv_temp: list[TelemInfo] = field(default_factory=list)
    rr_inv_temp: list[TelemInfo] = field(default_factory=list)
    rl_inv_temp: list[TelemInfo] = field(default_factory=list)
    fr_igbt_temp: list[TelemInfo] = field(default_factory=list)
    fl_igbt_temp: list[TelemInfo] = field(default_factory=list)
    rr_igbt_temp: list[TelemInfo] = field(default_factory=list)
    rl_igbt_temp: list[TelemInfo] = field(default_factory=list)
    tractive_current: list[TelemInfo] = field(default_factory=list)
    current_sensor_temp: list[TelemInfo] = field(default_factory=list)
    fr_torque_request: list[TelemInfo] = field(default_factory=list)
    torque_request: list[TelemInfo] = field(default_factory=list)
    rr_torque_request: list[TelemInfo] = field(default_factory=list)
    rl_torque_request: list[TelemInfo] = field(default_factory=list)
    fr_rpm: list[TelemInfo] = field(default_factory=list)
    fl_rpm: list[TelemInfo] = field(default_factory=list)
    rr_rpm: list[TelemInfo] = field(default_factory=list)
    rl_rpm: list[TelemInfo] = field(default_factory=list)
    power: list[TelemInfo] = field(default_factory=list)

data: Data = Data()
changedField = ""
cv: threading.Condition = threading.Condition()


"""
    TODO: Data will now be sent in a json object that has:
    {
        type: String,
        timestamp: double, // Since car started
        value: varying number/bool,
    }
"""
@app.route("/data", methods=["POST"])
def post_data():
    global changedField
    # global telemInfoSchema
    json = request.get_json()
    telem_info = telemInfoSchema.load(json)
    print(telem_info)
    match telem_info.telem_type: # type: ignore
        case "position":
            for i in range(0,len(telem_info.value)): # type: ignore
                telem_info.values[i] = telem_info.value[i]/100000 # type: ignore
            data.position.append(telem_info) # type: ignore
        case "velocity":
            data.velocity.append(telem_info) # type: ignore
        case "acceleration":
            data.acceleration.append(telem_info) # type: ignore
        case "state":
            data.state.append(telem_info) # type: ignore
            if(telem_info.value[0] == 4): # type: ignore
                clear_data()
        case "bms_fault_code":
            data.bms_fault_code.append(telem_info) # type: ignore
        case "pack_voltage":
            data.pack_voltage.append(telem_info) # type: ignore
        case "max_cell_temp":
            data.max_cell_temp.append(telem_info) # type: ignore
        case "cell_voltages":
            data.cell_voltages.append(telem_info) # type: ignore
        case "fr_motor_temp":
            data.fr_motor_temp.append(telem_info) # type: ignore
        case "fl_motor_temp":
            data.fl_motor_temp.append(telem_info) # type: ignore
        case "rr_motor_temp":
            data.rr_motor_temp.append(telem_info) # type: ignore
        case "rl_motor_temp":
            data.rl_motor_temp.append(telem_info) # type: ignore
        case "fr_inv_temp":
            data.fr_inv_temp.append(telem_info) # type: ignore
        case "fl_inv_temp":
            data.fl_inv_temp.append(telem_info) # type: ignore
        case "rr_inv_temp":
            data.rr_inv_temp.append(telem_info) # type: ignore
        case "rl_inv_temp":
            data.rl_inv_temp.append(telem_info) # type: ignore
        case "fr_igbt_temp":
            data.fr_igbt_temp.append(telem_info) # type: ignore
        case "fl_igbt_temp":
            data.fl_igbt_temp.append(telem_info) # type: ignore
        case "rr_igbt_temp":
            data.rr_igbt_temp.append(telem_info) # type: ignore
        case "rl_igbt_temp":
            data.rl_igbt_temp.append(telem_info) # type: ignore
        case "tractive_current":
            data.tractive_current.append(telem_info) # type: ignore
        case "current_sensor_temp":
            data.current_sensor_temp.append(telem_info) # type: ignore
        case "fr_torque_request":
            data.fr_torque_request.append(telem_info) # type: ignore
        case "fl_torque_request":
            data.torque_request.append(telem_info) # type: ignore
        case "rr_torque_request":
            data.rr_torque_request.append(telem_info) # type: ignore
        case "rl_torque_request":
            data.rl_torque_request.append(telem_info) # type: ignore
        case "fr_rpm":
            data.fr_rpm.append(telem_info) # type: ignore
        case "fl_rpm":
            data.fl_rpm.append(telem_info) # type: ignore
        case "rr_rpm":
            data.rr_rpm.append(telem_info) # type: ignore
        case "rl_rpm":
            data.rl_rpm.append(telem_info) # type: ignore
        case "power":
            data.power.append(telem_info) # type: ignore
        case _:
            return jsonify({"message": "Data Recieved"}), 200
    with cv:
        changedField = telem_info.telem_type # type: ignore
        cv.notify_all()
    return jsonify({"message": "Data Recieved"}), 200

@app.route("/stream")
def stream_data():
    """Stream sensor data using server-sent events."""
    def generate():
        global changedField
        while True:
            datum = TelemInfo()
            with cv:
                while changedField == "":
                    cv.wait(timeout=15)
                if changedField == "CLEAR":
                    yield "event: clear_data\ndata: {}"
                datum = getattr(data, changedField, [TelemInfo("unhandled", 0, [])])[-1]
                changedField = ""
            yield f"event: data_update\ndata: {telemInfoSchema.dumps(datum)}\n\n"

    return Response(generate(), mimetype="text/event-stream")

@app.route("/data/clear", methods=["DELETE"]) # type: ignore
def clear_data():
    # I hate python
    global data
    global changedField
    data = Data()
    changedField = "CLEAR"
    return 204

@app.route("/current") 
def get_current_data():
    return jsonify({
        'position': [telemInfoSchema.dumps(datum) for datum in data.position],
        'velocity': [telemInfoSchema.dumps(datum) for datum in data.velocity],
        'acceleration': [telemInfoSchema.dumps(datum) for datum in data.acceleration],
        'state': [telemInfoSchema.dumps(datum) for datum in data.acceleration],
        'bms_fault_code': [telemInfoSchema.dumps(datum) for datum in data.acceleration],
        'pack_voltage': [telemInfoSchema.dumps(datum) for datum in data.acceleration],
        'max_cell_temp': [telemInfoSchema.dumps(datum) for datum in data.acceleration],
        'cell_voltages': [telemInfoSchema.dumps(datum) for datum in data.acceleration],
        'fr_motor_temp': [telemInfoSchema.dumps(datum) for datum in data.acceleration],
        'fl_motor_temp': [telemInfoSchema.dumps(datum) for datum in data.acceleration],
        'rr_motor_temp': [telemInfoSchema.dumps(datum) for datum in data.acceleration],
        'rl_motor_temp': [telemInfoSchema.dumps(datum) for datum in data.acceleration],
        'fr_inv_temp': [telemInfoSchema.dumps(datum) for datum in data.acceleration],
        'fl_inv_temp': [telemInfoSchema.dumps(datum) for datum in data.acceleration],
        'rr_inv_temp': [telemInfoSchema.dumps(datum) for datum in data.acceleration],
        'rl_inv_temp': [telemInfoSchema.dumps(datum) for datum in data.acceleration],
        'fr_igbt_temp': [telemInfoSchema.dumps(datum) for datum in data.acceleration],
        'fl_igbt_temp': [telemInfoSchema.dumps(datum) for datum in data.acceleration],
        'rr_igbt_temp': [telemInfoSchema.dumps(datum) for datum in data.acceleration],
        'rl_igbt_temp': [telemInfoSchema.dumps(datum) for datum in data.acceleration],
        'tractive_current': [telemInfoSchema.dumps(datum) for datum in data.acceleration],
        'current_sensor_temp': [telemInfoSchema.dumps(datum) for datum in data.acceleration],
        'fr_torque_request': [telemInfoSchema.dumps(datum) for datum in data.acceleration],
        'torque_request': [telemInfoSchema.dumps(datum) for datum in data.acceleration],
        'rr_torque_request': [telemInfoSchema.dumps(datum) for datum in data.acceleration],
        'rl_torque_request': [telemInfoSchema.dumps(datum) for datum in data.acceleration],
        'fr_rpm': [telemInfoSchema.dumps(datum) for datum in data.acceleration],
        'fl_rpm': [telemInfoSchema.dumps(datum) for datum in data.acceleration],
        'rr_rpm': [telemInfoSchema.dumps(datum) for datum in data.acceleration],
        'rl_rpm': [telemInfoSchema.dumps(datum) for datum in data.acceleration],
        'power': [telemInfoSchema.dumps(datum) for datum in data.acceleration],
    })

@app.route("/maps")
def get_current_map_data():
    with open("map_images/sat_images.json") as f:
        data = json.load(f)
        for i in range(0,len(data)):
            del (data[i])["file_path"]
        return jsonify(data)

@app.route("/maps/<map_name>")
def get_map(map_name):
    with open("map_images/sat_images.json") as f:
        current_map_data = json.load(f)
        for map_data in current_map_data:
            if(map_data["map_name"] == map_name):
                return send_from_directory("map_images", map_data["file_path"], as_attachment=True)
    return send_from_directory("map_images", "1.png", as_attachment=True)


@app.route("/")
def hello_world():
    return "<p>Hello, World!</p>"