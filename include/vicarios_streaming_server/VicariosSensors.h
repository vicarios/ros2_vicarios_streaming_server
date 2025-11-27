#pragma once

#include <iostream>
#include <map>
#include <string>
#include <vector>
#include <set>
#include <stdlib.h>

#include "vicarios_streaming_server/Param.h"

using namespace std;


namespace VicariosSensors
{
	enum StreamType
	{
		NONE,
		VIDEO,
		POINTCLOUD,
		COMBINED,
		AUDIO
	};


	extern std::set<int> assigned_ports;

	void AvailableSensors(std::vector<SensorInfo>& sensor_info_vector);
	void GetAvailableZedCameras(std::vector<SensorInfo>& sensor_info_vector);
	void GetAvailableRSCameras(std::vector<SensorInfo>& sensor_info_vector);
	void GetAvailableMicrophones(std::vector<SensorInfo>& sensor_info_vector);
	void GetCamera(string camera_name, std::vector<SensorInfo>& sensor_info_vector, string ui_friendly_name = "");
	void AddUSBCamera(string camera_name, std::vector<SensorInfo>& sensor_info_vector, string usb_camera_path);

	string GetStdoutFromCommand(string);
	int GetRandomPort();
	void ResetAssignedPorts();

	void CloseAllZEDs();
}

class AvailableSensor
{

private:
	std::vector<int> vectorOfPorts;

public:

	int getPort(int);
	void generatePorts(int);


};
