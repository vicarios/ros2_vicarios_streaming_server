#pragma once

#include "vicarios_streaming_server/Buffer.h"
#include "vicarios_streaming_server/Param.h"

// these are actually also included through the Param.h and Buffer.h headers
#include <iostream>
#include <thread>
#include <map>

using namespace std;


class Sensor
{
private:

	Settings currSettings;
	Buffer* buffer = nullptr;

	std::thread* SensorThreadPtr = nullptr;
	bool bRunning = false;
	bool bStopThread = false;

	int subscribers = 0;

	void zedThread(int pc_type, int view, int quality, string serial, int framerate, float depthRange, std::string id, string imageType);
	void realSenseThread(int pc_type, int view, int quality, string serial, int framerate, float depthRange, std::string id, int pclPort);
	void thermalCamThread(std::string id);


	void stopSensorThread();
	bool joinSensor();

	void startZedThread();
	void startRealSenseThread();
	void startThermalCamThread();

    // todo: this for now is only going to be working for our endoscopic camera
    void StartUSBCameraThread();
    void USBCameraThread( int _width, int _height);

	bool isItZed();
	bool isItRS();
	bool IsUSBCamera();
        bool isThermalCam();



	inline float convertColor(float colorIn);

public:
	~Sensor();
	Sensor(Settings _currSettings);
	bool isItRunning();
	void Stop();
	void startSensor();
	void stopSensor();

	//TODO: this stuff should be secured with a mutex
	inline int GetSubscribersNum() {return subscribers;}
	inline void AddSubscriber() {subscribers++;}
	inline void RemoveSubscriber()
	{
		subscribers--;
		if(subscribers < 0)
			subscribers = 0;
	}





	Buffer* GetBuffer();
	//Don't we need void stopSensor(const Setting* paramObj);


private:
	//todo: get rid of this ambiguity!!!!!!
	void StopThread();

};
