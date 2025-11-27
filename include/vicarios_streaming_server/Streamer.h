#pragma once

#include <iostream>
#include <string>
#include <thread>
#include <stdlib.h>

#include <pcl/point_cloud.h>
#include <pcl/point_types.h>

#include "vicarios_streaming_server/Buffer.h"
#include "vicarios_streaming_server/Param.h"

class Buffer;
class Sensor;

class Streamer
{
private:
	typedef pcl::PointCloud<pcl::PointXYZRGB> pclDataType;

	static std::map<string, int> videoStreamerIndex;
	static std::map<string, int> pclStreamerIndex;

	std::thread* videoStreamThreadPtr = nullptr;
	bool bVideoRunning = false;
	bool bStopVideoThread = false;

	bool bPclRunning = false;
	bool bStopPclThread = false;
	std::thread* pclStreamThreadPtr = nullptr;

	Sensor* sensorObj = nullptr;

	bool bIsRunning = false;

public:


	Buffer* buffObj = nullptr;

	Settings currSettings;



	/*start = _currSettings.bolON;
	newParameters = _currSettings.newParameters;
	streamSelector = _currSettings.stream;*/

	void videoStreamer(string bitrate, string ip, int videoPort, string id, string imageType, int framerate, Buffer* buffer);
	bool stopVideo();
	bool joinVideo();
	void stopVideoStreamThread();
	void startVideoStreamThread();


	void pclStreamer(int pclPort, string id, Buffer* buffer);
	void pclStreamer_async(int, string id, Buffer* buffer);
	bool stopPcl();
	bool joinPcl();

	void startPclStreamThread();
	std::string stopPclStreamThread();

	inline void ResetSensorObject(){sensorObj = nullptr;}


	std::condition_variable StopCalled;
	std::mutex PointCloudStreamingMutex;


	std::string stopAudioStreamProcess();

public:
	Streamer(Settings _currSettings, Sensor* _sensor = nullptr);
	Streamer(std::string _id, int _streamSelector);
	~Streamer();
	string startStream();
	string stopStream();
	bool IsRunning() {return bIsRunning;}

	pcl::PointCloud<pcl::PointXYZRGB>::Ptr GrabPointCloud();

	inline Sensor* GetSensor(){return sensorObj;}
	inline void SetSensorObject(Sensor* _sensor){sensorObj = _sensor;}

	// point cloud filtering

	float pos_x = 0;
	float pos_y = 0;
	float pos_z = -0.6;

	float radius = 1.0;
	float x_off = 1.5;
	float y_off = 1.5;
	float z_off = 1.5;
};
