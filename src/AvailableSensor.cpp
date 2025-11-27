#include "vicarios_streaming_server/AvailableSensor.h"

#include <sl/Camera.hpp>
#include <librealsense2/rs.hpp>

extern "C"
{
  #include "mic.h"
}

void AvailableSensor::generatePorts(int nb_random_ports_needed)
{
	//srand(time(NULL));
	for(int i=0; i <= nb_random_ports_needed; i++)
  {
		int a = 1000+(rand()%9000);
		vectorOfPorts.push_back(a);
	}
}

int AvailableSensor::getPort(int index)
{
	return vectorOfPorts.at(index);
}

map<int, int> AvailableSensor::checkZed()
{
    //todo: this part can be done dynamically
	const int MAX_ZED = 12;
    // actually, why use an array and pointers, when we are not actually storing these cameras? see for loop later
	//sl::Camera* zed[MAX_ZED];
	sl::InitParameters params;
	vector<sl::DeviceProperties> devList = sl::Camera::getDeviceList();
	int nb_detected_zed = devList.size();
	cout <<"No. of ZED Found: "<< nb_detected_zed <<endl;

	map<int, int> zedMap;

	/*if(nb_detected_zed == 0)
  {
		cout<< "No Zed Found" <<endl;
		zedMap.insert(make_pair(0, 0));
	}
	else*/
    //{
    	// Create an initialize each ZED camera
    	for (int i = 0; i < nb_detected_zed; i++)
        {
            sl::Camera currZed;

    		params.input.setFromCameraID(i);
    		sl::ERROR_CODE ret_state = currZed.open(params);

        	if(ret_state != sl::ERROR_CODE::SUCCESS)
            {
        		cout<< "ZED Camera Error: this camera will not be used." <<endl;
                // why was the server adding a fake camera?
        		//zedMap.insert(make_pair( -1, -1));
        	}
        	else
            {
                cout<< "ZED Camera successfully opened to retrieve information." <<endl;

                auto camera_infos = currZed.getCameraInformation();
                int serial_number = camera_infos.serial_number;

                // for some reason, IDs start from 1
                int id = i+1;

        		zedMap.insert(make_pair(id, serial_number));
                cout << "ZED no. " << id << " = " <<" sn :"<< serial_number <<endl;

                currZed.close();
        		//delete zed[i];
        	}
    	}


	//}
	return zedMap;
}

map<int, string> AvailableSensor::checkRS()
{
	rs2::context ctx;
	rs2::device_list devices_list = ctx.query_devices(); //was auto
	cout << "Number of Real Sense Detected :" << devices_list.size() << endl;

	map<int, string> rsMap;

	/*if(devices_list.size() == 0)
  {
		rsMap.insert(make_pair( 0, "0"));
	}
	else*/
  {
    int count = 0;

    try
    {
      for(const rs2::device& device : devices_list)
      {
        int id = count + 1;
        string serial = device.get_info(RS2_CAMERA_INFO_SERIAL_NUMBER);
        rsMap.insert(make_pair(id, serial));
        cout << "Real Sense no. " << (id) << " = " <<" sn :"<< serial <<endl;

        count++;
      }
    }
    catch (const std::exception& e)
    {
        cout << "ERORR! Could not properly retrieve list of Real Sense devices!"<<endl;
    }


		/*for(int i=0; i < devices_list.size(); ++i)
    {
			//rs2::device dev = devices_list.operator[](i);

      rs2::device dev = devices_list.find(i);
			cout << "Real Sense no. " << (i+1) << " = " <<" sn :"<< dev.get_info(RS2_CAMERA_INFO_SERIAL_NUMBER) <<endl;
			rsMap.insert(make_pair((i+1), dev.get_info(RS2_CAMERA_INFO_SERIAL_NUMBER)));
		}*/
	}
	return rsMap;
}

int AvailableSensor::checkMicConfig()
{
	return checkMic();
}

string AvailableSensor::GetStdoutFromCommand(string cmd)
{
	string data;
	FILE * stream;
	const int max_buffer = 256;
	char buffer[max_buffer];
	cmd.append(" 2>&1");

	stream = popen(cmd.c_str(), "r");
	if(stream)
  {
  	while(!feof(stream))
    {
  		if(fgets(buffer, max_buffer, stream) != NULL) data.append(buffer);
  			pclose(stream);
    }
	}
	return data;
}

int AvailableSensor::checkThermal()
{
	string cameraName = "FLIR_Ex-Series\0";

    int maxCamNo = 5;//stoi(GetStdoutFromCommand("v4l2-ctl --list-devices | grep '/dev' | wc -l"));
	const int maxTriesNum = maxCamNo;

	// todo: does this 10 have anything to do with the number of potential sensors defined in Streaner.h? It doesn't seem so...
	for(int i = 0; i < maxTriesNum; i++)
	{
		string command = "udevadm info --query=all /dev/video" + to_string(i) + " |  grep 'ID_MODEL=FLIR_Ex-Series'| grep -o 'FLIR_Ex-Series'";
		string returnString = GetStdoutFromCommand(command);
		int a = cameraName.compare(returnString);
		//cout<<"return : "<< returnString << "a : "<< a <<endl;
		if( a == -1)
		{
			return 1;
		}
	}
	return 0;
}

bool AvailableSensor::IsCameraAvailable(string _cameraName)
{
	const string cameraName = _cameraName + "\0";

    int maxCamNo = 5;//stoi(GetStdoutFromCommand("v4l2-ctl --list-devices | grep '/dev' | wc -l"));
	const int maxTriesNum = maxCamNo;

	// todo: does this 10 have anything to do with the number of potential sensors defined in Streaner.h? It doesn't seem so...
	for(int i = 0; i <  maxTriesNum; i++)
    {
  		string command = "udevadm info --query=all /dev/video" + to_string(i) + " |  grep 'ID_MODEL=" + _cameraName + "'| grep -o '"+ _cameraName + "'";
  		string returnString = GetStdoutFromCommand(command);
  		int a = cameraName.compare(returnString);
  		//cout<<"return : "<< returnString << "a : "<< a <<endl;
  		if( a == -1)
      {
  			return 1;
  		}
	  }
	return 0;
}

void AvailableSensor::CloseAllZEDs()
{
    vector<sl::DeviceProperties> devList = sl::Camera::getDeviceList();
	int nb_detected_zed = devList.size();

	for (int i = 0; i < nb_detected_zed; i++)
	{
		sl::Camera currZed;

		sl::ERROR_CODE ret_state = currZed.open();

		if(ret_state != sl::ERROR_CODE::SUCCESS)
		{
            //nothing
		}
		else
		{
			cout<< "Ensuring ZED camera "<< i+1 << " out of " << nb_detected_zed << " is closed" <<endl;
			currZed.close();
		}
	}
}
