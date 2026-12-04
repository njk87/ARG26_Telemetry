# A test script to send data to imitate the telem from the car
from time import sleep
from typing import Any
import requests
from random import random, randint

i = 0
while(True):
    data: dict = {}
    if i%(randint(2,4)) == 0:
        data = {
            "timestamp": i*2,
            "telem_type": "velocity",
            "value": [random() * 60, random()*60]
        }
    if i%(randint(3,5)) == 0:
        data = {
            "timestamp": i*2,
            "telem_type": "power",
            "value": [random() * 30, random()*30]
        }
    if(len(data.keys()) > 1):
        print(str(data))
        requests.post(
            "http://localhost:5000/data",
            json = data
        )
    i += 1
    sleep(2)