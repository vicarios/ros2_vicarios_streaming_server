#pragma once

#include <iostream>
#include <string>
#include <stdlib.h>

#include "vicarios_interfaces/srv/available_server_streams.hpp"
#include "vicarios_interfaces/msg/audio_stream_description.hpp"
#include "vicarios_interfaces/msg/point_cloud_stream_description.hpp"
#include "vicarios_interfaces/msg/video_stream_description.hpp"


using VideoStreamRequest = vicarios_interfaces::msg::VideoStreamRequest;
using PointCloudStreamRequest = vicarios_interfaces::msg::PointCloudStreamRequest;
using VideoPointCloudCombinedRequest = vicarios_interfaces::msg::VideoPointCloudCombinedRequest;
using AudioStreamRequest = vicarios_interfaces::msg::AudioStreamRequest;






using namespace std;

// this could be improved with some enums, instead of using a bool for each type of sensor, etc
struct SensorInfo
{
	string name = "";
	string serial_str = "";
	bool status = false;
	int audioPort = -1;
	int videoPort = -1;
	int pclPort = -1;
	bool isItZed = false;
	bool isItRS = false;
        bool isUSBCam = false;
        bool isThermalCam = false;
	bool isVideoOnly = false;
	int index = -1;
	string usbCameraPath = "";
};


class Settings
{

public:

    Settings(string _ip);
	Settings(){};

	Settings(const Settings& other)
    {
		id = other.id;
		pc_type = other.pc_type;
		framerate = other.framerate;
		bitrate = other.bitrate;
		quality = other.quality;
		view = other.view;
		imageType = other.imageType;
		depthRange = other.depthRange;

		serial = other.serial;
		bolON = other.bolON;
		newParameters = other.newParameters;

		stream = other.stream;
		audioPort = other.audioPort;
		videoPort = other.videoPort;
		pclPort = other.pclPort;
		ip = other.ip;

		isItZed = other.isItZed;
                isItRS = other.isItRS;
                isUSBCam = other.isUSBCam;
                isThermalCam = other.isThermalCam;

		usbCameraPath = other.usbCameraPath;
    }

    Settings& operator=(const Settings& other)
    {
		id = other.id;
		pc_type = other.pc_type;
		framerate = other.framerate;
		bitrate = other.bitrate;
		quality = other.quality;
		view = other.view;
		imageType = other.imageType;
		depthRange = other.depthRange;

		serial = other.serial;
		bolON = other.bolON;
		newParameters = other.newParameters;

		stream = other.stream;
		audioPort = other.audioPort;
		videoPort = other.videoPort;
		pclPort = other.pclPort;
		ip = other.ip;

		isItZed = other.isItZed;
	    isItRS = other.isItRS;
	    isUSBCam = other.isUSBCam;
            isThermalCam = other.isThermalCam;


		usbCameraPath = other.usbCameraPath;

        return *this;
    }

	string id;
	int  pc_type;
	int framerate;
	string bitrate;
	int quality;
	int view;
	string imageType;
	float depthRange;

	string serial;
	bool bolON;
	bool newParameters;

	int stream;
	int audioPort;
	int videoPort;
	int pclPort;
	string ip;

	string usbCameraPath = "";
	bool isItZed = false;
	bool isItRS = false;
	bool isUSBCam = false;
        bool isThermalCam = false;

	bool CompareSettings(const Settings _settings_to_compare);

    //void SetFromVideoStreamRequest(const vicarios_interfaces::msg::VideoStreamRequest & req, bool bVerbose = false );
	
	void SetFromVideoStreamRequest(VideoStreamRequest _request, bool bVerbose = false);
	void SetFromPCStreamRequest(PointCloudStreamRequest _request, bool bVerbose = false);
	void SetFromCombinedStreamRequest(VideoPointCloudCombinedRequest _request, bool bVerbose = false);
	void SetFromAudioStreamRequest(AudioStreamRequest _request, bool bVerbose = false);

	void SetBitRate(int _bitRate, bool bVerbose = false);
	void SetQuality(int _quality, bool bVerbose = false);
	void SetStereoSettings(int _stereoSettings, bool bVerbose = false);
	void SetPointCloudType(int _pcType, bool bVerbose = false);
	void SetDepthRange(float _depthRange, bool bVerbose = false);
	void SetPointCloudSettings(int _pcType, float _depthRange, bool bVerbose = false);
	void SetIOs(SensorInfo _info);



	const int ZED = 1;
	const int RS = 2;

	static const int VIDEO_STREAM = 1;
	static const int PCL_STREAM = 2;
	static const int AUDIO_STREAM = 3;
	static const int COMBINED_STREAM = 4;

	// checks if the two provided settings have the same value for most important fields
	static bool AreTheSame(Settings _a, Settings _b);
};
