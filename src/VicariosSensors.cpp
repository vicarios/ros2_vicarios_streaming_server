#include "vicarios_streaming_server/VicariosSensors.h"
#include "vicarios_streaming_server/Param.h"
#include "vicarios_streaming_server/Settings.h"

#include <sl/Camera.hpp>
#include <librealsense2/rs.hpp>

/*extern "C"
{
  #include "mic.h"
}*/


#define THERMAL_CAMERA_ID "FLIR_Ex-Series"
#define ENDOSCOPIC_CAMERA_ID "Teslong_Camera"

#define ZED_MINI_SERIAL_1 17772407
#define RS_VICARIOS_SERIAL_1 "814412071541"
#define RS_DLS_SERIAL_1 "832112070933"
#define RS_DLS_SERIAL_2 "831612073160"
#define RS_DLS_SERIAL_3 "832112073534"


std::set<int> VicariosSensors::assigned_ports;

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


void VicariosSensors::ResetAssignedPorts()
{
    assigned_ports.clear();
}

// watch out! We are not checking if we reached max number of ports...not realistic, but still
// also, we are not checking if the port is already in use.
int VicariosSensors::GetRandomPort()
{
    bool bValid = false;

    while(!bValid)
    {
        int random_port = 1000+(rand()%9000);

        bool bAlreadyExists = assigned_ports.find(random_port) != assigned_ports.end();

        if(!bAlreadyExists)
        {
            assigned_ports.insert(random_port);
            bValid = true;
            return random_port;
        }
    }
    
    return 0;
}

void VicariosSensors::AvailableSensors(std::vector<SensorInfo>& sensor_info_vector)
{
    ResetAssignedPorts();

	/** Check Sensors **/
    GetAvailableZedCameras(sensor_info_vector);
    GetAvailableRSCameras(sensor_info_vector);
    GetAvailableMicrophones(sensor_info_vector);
    //GetCamera(THERMAL_CAMERA_ID, sensor_info_vector, "Thermal_Cam");
   // GetCamera(ENDOSCOPIC_CAMERA_ID, sensor_info_vector, "Endoscopic_Cam");


	for(SensorInfo &sensor : sensor_info_vector) // access by reference to avoid copying
	{
	    //Buffer::AddSensorBufferID(sensor.name);
		cout << "Adding Sensor: "<< sensor.name << endl;
	}


	cout << "Total no. of sensors detected:" <<sensor_info_vector.size() << endl << endl;

}

void VicariosSensors::GetAvailableZedCameras(std::vector<SensorInfo>& sensor_info_vector)
{
	sl::InitParameters params;
	vector<sl::DeviceProperties> devList = sl::Camera::getDeviceList();
	int nb_detected_zed = devList.size();

	cout <<endl<<"No. of ZED found: "<< nb_detected_zed <<endl;

	// In order to get info about each camera, we open connection and then close
	for (int i = 0; i < nb_detected_zed; i++)
    {
        sl::Camera currZed;

        // for some reason, IDs start from 1
        int id = i+1;

		params.input.setFromCameraID(i);
		sl::ERROR_CODE ret_state = currZed.open(params);

    	if(ret_state != sl::ERROR_CODE::SUCCESS)
        {
    		cout<< "ZED Camera Error: ZED_"<< id <<" will not be used." <<endl;
    	}
    	else
        {
            cout<< "ZED Camera connection successfully opened to retrieve information." <<endl;

            // get camera info / serial number
            auto camera_info = currZed.getCameraInformation();

            int serial_number = camera_info.serial_number;

            SensorInfo sensor_data;

            sensor_data.name= "ZED_" + std::to_string(id);

            if(serial_number == ZED_MINI_SERIAL_1)
			{

				sensor_data.name = "ZED_MINI_FRONT";
			}

            sensor_data.serial_str = std::to_string(serial_number);
            sensor_data.index= i;
            sensor_data.status=true;
			sensor_data.isItZed = true;
			sensor_data.isItRS = false;
			sensor_data.isVideoOnly = false;
			sensor_data.audioPort;
			sensor_data.videoPort = GetRandomPort();
			sensor_data.pclPort = GetRandomPort();

			sensor_info_vector.push_back(sensor_data);

            currZed.close();

            cout << "\tZED_" << sensor_data.name << " / " <<" serial: "<< serial_number <<endl;
    	}
	}

}

void VicariosSensors::GetAvailableRSCameras(std::vector<SensorInfo>& sensor_info_vector)
{
	rs2::context ctx;
	rs2::device_list devices_list = ctx.query_devices(); //was auto
	cout <<endl<< "Number of Real Sense Detected :" << devices_list.size() << endl;

    int i = 0;

    for(const rs2::device& device : devices_list)
    {
        int id = i + 1;

        string serial_number = "";
        try
        {
            serial_number = device.get_info(RS2_CAMERA_INFO_SERIAL_NUMBER);
        }
        catch (const rs2::error& e)
		{
		    std::cerr << "RealSense error calling " << e.get_failed_function() << "(" << e.get_failed_args() << "):\n    " << e.what() << std::endl;
            cout<<"Error while retrieving Realsense serial number. Skipping this camera."<<endl;
            break;
		}

        cout << "\tReal Sense no. " << (id) << " = " <<" sn :"<< serial_number <<endl;

        SensorInfo sensor_data;
		sensor_data.name= "RS_"+std::to_string(id);
		sensor_data.serial_str = serial_number;
		sensor_data.status=true;
		sensor_data.isItRS=true;
		sensor_data.isItZed=false;
		sensor_data.audioPort;
		sensor_data.videoPort = GetRandomPort();

		if(RS_WITH_DEPTH)
		{
			sensor_data.isVideoOnly = false;
			sensor_data.pclPort = GetRandomPort();
		}
		else
		{
			sensor_data.isVideoOnly = true;
		}



        if(serial_number == RS_VICARIOS_SERIAL_1)
        {

            sensor_data.name = "RS_HAND";
        }

        if(serial_number == RS_DLS_SERIAL_1)
        {

            sensor_data.name = "RS_FRONT";
        }

        if(serial_number == RS_DLS_SERIAL_2)
        {

            sensor_data.name = "RS_TOP";
        }

        if(serial_number == RS_DLS_SERIAL_3)
        {

            sensor_data.name = "RS_REAR";
        }

		sensor_info_vector.push_back(sensor_data);

        i++;
    }



}

void VicariosSensors::GetAvailableMicrophones(std::vector<SensorInfo>& sensor_info_vector)
{
    bool bFound = false;

    const int res = 0 /*checkMic()*/;

    if(res == 1)
        bFound = true;

    if(bFound)
    {
        SensorInfo sensor_data;
		sensor_data.name="MICROPHONE";
		sensor_data.serial_str="";
		sensor_data.status=true;
		sensor_data.audioPort = GetRandomPort();
		sensor_data.videoPort;
		sensor_data.pclPort;
		sensor_info_vector.push_back(sensor_data);
    }
}

string VicariosSensors::GetStdoutFromCommand(string cmd)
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

void VicariosSensors::AddUSBCamera(string camera_name, std::vector<SensorInfo>& sensor_info_vector, string usb_camera_path)
{
    SensorInfo sensor_data;
    sensor_data.name = camera_name;
    sensor_data.serial_str="";
    sensor_data.status=true;
    sensor_data.audioPort;
    sensor_data.videoPort = GetRandomPort();
    sensor_data.pclPort;
    sensor_data.isVideoOnly = true;
    sensor_data.usbCameraPath = usb_camera_path;
    sensor_data.isItZed = false;
	sensor_data.isItRS = false;
	sensor_data.isUSBCam = true;

    sensor_info_vector.push_back(sensor_data);
}

void VicariosSensors::GetCamera(string camera_name, std::vector<SensorInfo>& sensor_info_vector, string ui_friendly_name)
{
	//string cameraName = "FLIR_Ex-Series\0";

    const string camera_name_t = camera_name + "\0";

    if(ui_friendly_name.compare("") == 0)
        ui_friendly_name = camera_name;

    cout<<endl<<"Searching for "<<camera_name <<" (aka "<< ui_friendly_name<< ")"<<endl;

    bool bFound = false;

    int maxCamNo = stoi(GetStdoutFromCommand("v4l2-ctl --list-devices | grep '/dev' | wc -l"));
	const int maxTriesNum = maxCamNo;

	// todo: does this 10 have anything to do with the number of potential sensors defined in Streaner.h? It doesn't seem so...
	for(int i = 0; i < maxTriesNum; i++)
	{
		string command = "udevadm info --query=all /dev/video" + to_string(i) + " |  grep 'ID_MODEL=" + camera_name + "'| grep -o '"+ camera_name + "'";
		string returnString = GetStdoutFromCommand(command);
		int a = camera_name_t.compare(returnString);



		if( a == -1)
			bFound = true;
	}

    if (bFound)
    {
                SensorInfo sensor_data;
		sensor_data.name = ui_friendly_name;
		sensor_data.serial_str="";
		sensor_data.status=true;
		sensor_data.audioPort;
		sensor_data.videoPort = GetRandomPort();
		sensor_data.pclPort;
		sensor_data.isVideoOnly = true;
		sensor_info_vector.push_back(sensor_data);
                cout<<endl<<"Thermal camera: "<< ui_friendly_name<<endl;
    }
}


void VicariosSensors::CloseAllZEDs()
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
