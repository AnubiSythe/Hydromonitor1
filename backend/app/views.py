"""
Flask Documentation:     https://flask.palletsprojects.com/
Jinja2 Documentation:    https://jinja.palletsprojects.com/
Werkzeug Documentation:  https://werkzeug.palletsprojects.com/
This file creates your application.
"""

# from crypt import methods
import site 

from app import app, Config,  mongo, Mqtt
from flask import render_template, request, jsonify, send_file, redirect, make_response, send_from_directory 
from markupsafe import escape
from json import dumps, loads 
from werkzeug.utils import secure_filename
from datetime import datetime,timedelta, timezone
from os import getcwd
from os.path import join, exists
from time import time, ctime
from math import floor




#####################################
#   Routing for your application    #
#####################################

@app.route('/api/climo/get/<start>/<end>', methods=['GET']) 
def get_all(start, end):   
    '''RETURNS ALL THE DATA FROM THE DATABASE THAT EXIST IN BETWEEN THE START AND END TIMESTAMPS'''
    
    if request.method == "GET":
        '''Add your code here to complete this route'''
        try:
            START = escape(start)
            END = escape(end)
            data = mongo.getAllInRange(START, END)
            if data:
                return jsonify({"status":"found","data": data})
            
        except Exception as e:
            print(f"get_data error: f{str(e)}")
    
    # FILE DATA NOT EXIST
    return jsonify({"status":"not found","data":[]})

@app.route('/api/climo/temperature_mmar/<start>/<end>', methods=['GET'])
def get_temperature_mmar(start, end):
    '''RETURNS TEMPERATURE MMAR FROM THE DATABASE THAT EXIST IN BETWEEN THE START AND END TIMESTAMPS'''
    
    if request.method == "GET":
        try:
            START = escape(start)
            END = escape(end)
            temperature_mmar = mongo.temperatureMMAR(START, END)
            if temperature_mmar:
                return jsonify({"status":"found","data": temperature_mmar})
            
        except Exception as e:
            print(f"get_temperature_mmar error: f{str(e)}")
    
    # FILE DATA NOT EXIST
    return jsonify({"status":"not found","data":[]})

@app.route('/api/climo/humidity_mmar/<start>/<end>', methods=['GET'])
def get_humidity_mmar(start, end):
    '''RETURNS HUMIDITY MMAR FROM THE DATABASE THAT EXIST IN BETWEEN THE START AND END TIMESTAMPS'''
    
    if request.method == "GET": 
        '''Add your code here to complete this route'''
        try:
            START = escape(start)
            END = escape(end)
            humidity_mmar = mongo.humidityMMAR(START, END)
            if humidity_mmar:
                return jsonify({"status":"found","data": humidity_mmar})
            
        except Exception as e:
            print(f"get_humiditiy_mmar error: f{str(e)}")
    
    # FILE DATA NOT EXIST
    return jsonify({"status":"not found","data":[]})

@app.route('/api/climo/frequency/<variable>/<start>/<end>', methods=['GET'])
def get_frequency(variable, start, end):
    '''RETURNS FREQUENCY DISTRIBUTION FOR SPECIFIED VARIABLE'''

    if request.method == "GET": 
        '''Add your code here to complete this route'''
        try:
            VARIABLE = escape(variable)
            START = escape(start)
            END = escape(end)
            frequency = mongo.frequencyDistro(VARIABLE, START, END)
            if frequency:
                return jsonify({"status":"found","data": frequency})
            
        except Exception as e:
            print(f"get_frequency error: f{str(e)}")
    
    # FILE DATA NOT EXIST
    return jsonify({"status":"not found","data":[]})

@app.route('/api/file/download/<filename>', methods=['GET'])
def download(filename):
    '''RETURNS A FILE FROM THE UPLOADS FOLDER'''
    
    if request.method == "GET":
        '''Add your code here to complete this route'''
        directory   = join( getcwd(), Config.UPLOADS_FOLDER) 
        filePath    = join( getcwd(), Config.UPLOADS_FOLDER, filename) 

        # RETURN FILE IF IT EXISTS IN FOLDER
        if exists(filePath):        
            return send_from_directory(directory, filename)
    
    # FILE DOES NOT EXIST
    return jsonify({"status":"file not found"}), 404



@app.route('/api/file/upload',methods=["POST"])  
def upload():
    '''SAVES A FILE TO THE UPLOADS FOLDER'''

    if request.method == "POST": 
        file     = request.files['file']
        filename = secure_filename(file.filename)
        file.save(join(getcwd(),Config.UPLOADS_FOLDER , filename))
        return jsonify({"status":"File upload successful", "filename":f"{filename}" })




###############################################################
# The functions below should be applicable to all Flask apps. #
###############################################################
