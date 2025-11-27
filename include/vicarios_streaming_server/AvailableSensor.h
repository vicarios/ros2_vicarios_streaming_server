#pragma once

#include <iostream>
#include <map>
#include <string>
#include <vector>
#include <stdlib.h>

using namespace std;

class AvailableSensor
{

private:
	std::vector<int> vectorOfPorts;

public:

	int getPort(int);
	void generatePorts(int);

	//Check Functions
	int checkThermal();
	std::map<int, int> checkZed();
	std::map<int, string> checkRS();
	int checkMicConfig();
	string GetStdoutFromCommand(string);

	bool IsCameraAvailable(string _cameraName);

	static void CloseAllZEDs();
};
