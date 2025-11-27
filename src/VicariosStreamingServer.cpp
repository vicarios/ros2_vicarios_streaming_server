#include "vicarios_streaming_server/VicariosStreamingServer.h"
#include "vicarios_streaming_server/Sensor.h"
#include "vicarios_streaming_server/Streamer.h"
#include "vicarios_streaming_server/Param.h"

/*extern "C"
{
	#include "mic.h"
}*/

#define STEREOLABS_VID "2b03"
#define INTEL_VID "8086"
#define TESLONG_VID "f007"


// static variables
VicariosStreamingServer* VicariosStreamingServer::pinstance_{nullptr};
std::mutex VicariosStreamingServer::mutex_;

/**
 * The first time we call GetInstance we will lock the storage location
 *      and then we make sure again that the variable is null and then we
 *      set the value. RU:
 */
VicariosStreamingServer *VicariosStreamingServer::GetInstance(const std::string& value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (pinstance_ == nullptr)
    {
        pinstance_ = new VicariosStreamingServer(value);
    }
    return pinstance_;
}

void VicariosStreamingServer::OnUSBCameraConnected(string camera_name, string camera_path, string vendor_id)
{
	cout << "---> Connected " << camera_name << " at " << camera_path <<". VID: "<<vendor_id<< endl<<endl<<endl;

	if(vendor_id == STEREOLABS_VID)
	{
		cout << "Device is ZED camera, will not be used as regular USB camera " << endl;
		return;
	}

	if(vendor_id == INTEL_VID)
	{
		cout << "Device is Intel, so probably a Realsense camera, will not be used as regular USB camera " << endl;
		return;
	}

	if(vendor_id == TESLONG_VID)
	{
		// overwriting camera name
		camera_name = "Endoscopic";
	}

	if(camera_name == "" || camera_path == "")
	{
		cout << "invalid camera name or camera path, ignoring device." << endl;
		return;
	}

	VicariosSensors::AddUSBCamera(camera_name, sensor_info_vector, camera_path);
	usb_path_sensors_map.insert(std::pair<string, string>(camera_path, camera_name));

	// in case the stream has been stopped abruptedly
	TryToResumeUSBVideoPlayback(camera_name);
}

void VicariosStreamingServer::TryToResumeUSBVideoPlayback(string id)
{
	Streamer* StreamObj = GetStreamerFromID(id, VicariosSensors::StreamType::VIDEO);
	if(StreamObj)
	{
		// sensor might point to null in stramer, let's fix that
		Sensor* sensor = GetSensorFromID(id);
		if(sensor)
			StreamObj->SetSensorObject(sensor);

		if(!StreamObj->IsRunning())
	        StreamObj->startStream();
	}
}

void VicariosStreamingServer::OnUSBCameraDisconnected(string camera_name, string camera_path, string vendor_id)
{
	cout << "---> DISCONNECTED " << camera_name << " at " << camera_path <<". VID: "<<vendor_id<< endl;

	std::map<string, string>::iterator it = usb_path_sensors_map.find(camera_path);
	if(it != usb_path_sensors_map.end())
	{
		string id = it->second;
		usb_path_sensors_map.erase(it);

		bool bBypassDestruction = true;
		StopStream(id, VicariosSensors::StreamType::VIDEO, bBypassDestruction);
		RemoveSensorInfoWithID(id);
	}
}
//todo: this should maybe return the new stramer, from which one can get whatever needed, e,g, Settings
bool VicariosStreamingServer::StartStream(Settings& settings, VicariosSensors::StreamType stream_type)
{
    //Settings settings = settings;
    string id = settings.id;

    // Get the serial no, video port, pcl port and audio port
    for(SensorInfo& sensor_info : sensor_info_vector)
    {
        if(id == sensor_info.name)
        {
            settings.SetIOs(sensor_info);
            break;
        }
    }

    Sensor* sensor = GetSensorFromID(id);
    if(!sensor)
    {
        sensor = new Sensor(settings);
		sensors_map.insert(std::pair<string, Sensor*>(id, sensor));
    }

    bool bStreamAlreadyExists = DoesStreamExist(id, stream_type);

    Streamer* StreamObj = nullptr;

    if(!bStreamAlreadyExists)
    {
        StreamObj = new Streamer(settings, sensor);
    }

    switch (stream_type)
    {
        case VicariosSensors::StreamType::VIDEO:
        {
            // if there's no video stream existing for this sensor id we create it
            if(!bStreamAlreadyExists)
            {
                VideoStreamersMap[id] = StreamObj;
            }
            else //otherwise we just get it
            {
                StreamObj = VideoStreamersMap[id];
            }
        }
        break;

        case VicariosSensors::StreamType::POINTCLOUD:
        {
            // if there's no video stream existing for this sensor id we create it
            if(!bStreamAlreadyExists)
            {
                PCStreamersMap[id] = StreamObj;
            }
            else //otherwise we just get it
            {
                StreamObj = PCStreamersMap[id];
            }
        }
        break;

        case VicariosSensors::StreamType::COMBINED:
        {
            // if there's no video stream existing for this sensor id we create it
            if(!bStreamAlreadyExists)
            {
                CombinedStreamersMap[id] = StreamObj;
            }
            else //otherwise we just get it
            {
                StreamObj = CombinedStreamersMap[id];
            }
        }
        break;

        case VicariosSensors::StreamType::AUDIO:
        {
            //TODO: handle audio
			//return StartAudioStream(id);
        }
        break;

        default:

        break;
    }

    if(!StreamObj->IsRunning())
        StreamObj->startStream();

    if(StreamObj)
	{
		sensor->AddSubscriber();
        return true;
	}
    else
        return false;
}


bool VicariosStreamingServer::StopStream(string id, VicariosSensors::StreamType stream_type, bool bypass_destruction /*default = false*/)
{
    bool bStreamExists = DoesStreamExist(id, stream_type);

	bool bStopped = false;
	Streamer* streamObj = nullptr;

    if(bStreamExists)
    {
        switch (stream_type)
        {
            case VicariosSensors::StreamType::VIDEO:
            {
                streamObj = VideoStreamersMap[id];
                streamObj->stopStream();

				if(!bypass_destruction)
				{
                	VideoStreamersMap.erase(id);
                	delete streamObj;
				}
				else
				{
					streamObj->ResetSensorObject();
				}
                bStopped = true;
            }
            break;

            case VicariosSensors::StreamType::POINTCLOUD:
            {
                streamObj = PCStreamersMap[id];
                streamObj->stopStream();

				if(!bypass_destruction)
				{
                	PCStreamersMap.erase(id);
                	delete streamObj;
				}
				else
				{
					streamObj->ResetSensorObject();
				}

                bStopped = true;
            }
            break;

            case VicariosSensors::StreamType::COMBINED:
            {
                streamObj = CombinedStreamersMap[id];
                streamObj->stopStream();

				if(!bypass_destruction)
				{
                	CombinedStreamersMap.erase(id);
                	delete streamObj;
				}
				else
				{
					streamObj->ResetSensorObject();
				}
                bStopped = true;
            }
            break;

            case VicariosSensors::StreamType::AUDIO:
            {
				bStopped = true;
				//todo: properly handle this
            }
            break;

            default:

            break;
        }
    }


	if(bStopped)
	{
		Sensor* sensor = GetSensorFromID(id);
		if(sensor)
		{
			cout<<"Removing Streamer from subscription: Sensor Thread: "<<id<<endl;
			sensor->RemoveSubscriber();
			if(sensor->GetSubscribersNum() == 0)
			{
				cout<<"No subscribers, stopping"<<endl;

				sensors_map.erase(id);
				sensor->Stop();
				delete sensor;
				sensor = nullptr;
			}
		}
	}

	return false;
}


// we could have this running in a thread, as we do for the other streams,
// and keep it separated from the server itself, which doesn't need to know about this stuff
bool VicariosStreamingServer::StartAudioStream(std::string sensor_id)
{
    //Read the request
    string id = sensor_id;

    //req.audio_stream_req.sample_rate; //To be read in future

    string port = "-1";
    string ip = client_ip;

    //Get the audio port
    for(SensorInfo& sensor_info : sensor_info_vector)
    {
        if(id == sensor_info.name)
        {
            port = to_string(sensor_info.audioPort);
            break;
        }
    }

    //Turn on the Stream
    /*int a = waitTillMicAvailable(20);
    if (a == -1)
    {
        cout << "\tTimeout occured while checking for microphone availability."<<endl;
        return false;
    }
    else if (a == 1)
        cout <<"\tMicrophone is available!"<<endl;*/

    char *cip = &ip[0];
    char *cport = &port[0];

	//!!!!! WATCH OUT !!!!
	// this function runs C code that tries to perform a fork(), we should look into this, to avoid that.
	audio_pid = 0/*micStreamingOn(cip, cport)*/;
    //if(micStreamingOn(cip, cport))
	if(audio_pid > 0)
	{
	    bAudioStreamRunning = true;
	    audioPort = port;
	    cout<<"\tAudio streaming started at port: "<<port<<endl;
	    return true;
	}

	return false;
}

bool VicariosStreamingServer::StopAudioStream(std::string sensor_id)
{
    cout << "Stopping Audio stream:" << endl;

    if (/*micStreamingOff(audio_pid) == 0*/ false)
    {
        cout << "\tMic Turned Off" << endl;
		bAudioStreamRunning = false;
        return true;
    }
    else
    {
        cout << "\tMic Turn Off Failed" << endl;
        return false;
    }
}

void VicariosStreamingServer::UpdateAvailableSensors()
{
    // maybe clear sensor_info_vector
    VicariosSensors::AvailableSensors(sensor_info_vector);
}

void VicariosStreamingServer::GetSensorInfoVector(std::vector<SensorInfo>& out_sensor_info_vec)
{
    out_sensor_info_vec = sensor_info_vector;
}

Sensor* VicariosStreamingServer::GetSensorFromID(std::string sensor_id)
{
    auto itr = sensors_map.find(sensor_id);
      if (itr != sensors_map.end())
        return itr->second;

    return nullptr;
}


bool VicariosStreamingServer::DoesStreamExist(std::string sensor_id, VicariosSensors::StreamType stream_type)
{
    switch (stream_type)
    {
        case VicariosSensors::StreamType::VIDEO:
        {
            return VideoStreamersMap.find(sensor_id) != VideoStreamersMap.end();
        }
        break;

        case VicariosSensors::StreamType::POINTCLOUD:
        {
            return PCStreamersMap.find(sensor_id) != PCStreamersMap.end();
        }
        break;

        case VicariosSensors::StreamType::COMBINED:
        {
            return CombinedStreamersMap.find(sensor_id) != CombinedStreamersMap.end();
        }
        break;

        case VicariosSensors::StreamType::AUDIO:
        {
			return bAudioStreamRunning;
        }
        break;

        default:

        break;
    }

    return false;
}


Streamer* VicariosStreamingServer::GetStreamerFromID(std::string sensor_id, VicariosSensors::StreamType stream_type)
{
    if(DoesStreamExist(sensor_id, stream_type))
    {
        switch (stream_type)
        {
            case VicariosSensors::StreamType::VIDEO:
                return VideoStreamersMap[sensor_id];
            break;

            case VicariosSensors::StreamType::POINTCLOUD:
                return PCStreamersMap[sensor_id];
            break;

            case VicariosSensors::StreamType::COMBINED:
                return CombinedStreamersMap[sensor_id];
            break;

            case VicariosSensors::StreamType::AUDIO:
				return nullptr; // we don't really have a streamer currently...
            break;

            default:

            break;
        }
    }

    return nullptr;
}

bool VicariosStreamingServer::DoesSensorInfoExist(std::string sensor_id)
{
	for(SensorInfo &sensor : sensor_info_vector)
        if(sensor.name == sensor_id)
            return true;

    return false;
}


bool VicariosStreamingServer::RemoveSensorInfoWithID(std::string sensor_id)
{
	int i = -1;
	for(SensorInfo &sensor : sensor_info_vector)
    {
		i++;
        if(sensor.name == sensor_id)
            break;
    }

	if(i >= 0)
	{
		sensor_info_vector.erase(sensor_info_vector.begin() + i);
		return true;
	}

    return false;
}

bool VicariosStreamingServer::FindSensorInfoFromID(std::string sensor_id, SensorInfo& out_sensor_info)
{
    for(SensorInfo &sensor : sensor_info_vector)
    {
        if(sensor.name == sensor_id)
        {
            out_sensor_info = sensor;
            return true;
        }
    }

    return false;
}


void VicariosStreamingServer::PrintSensorInfo()
{
	cout << "##### Printing sensors information #####"<< endl <<endl;

	for(SensorInfo &sensor : sensor_info_vector) // access by reference to avoid copying
	{
		if(sensor.status)
		{
			cout <<"Name: "<<sensor.name << endl;

			cout <<"\tSerial Str: " <<sensor.serial_str << endl;

			if(sensor.audioPort > 0)
				cout <<"\tAudio Port: "<<sensor.audioPort << endl;

			if(sensor.videoPort > 0)
				cout <<"\tVideo Port: "<<sensor.videoPort << endl;

			if(sensor.pclPort > 0)
				cout <<"\tPCL Port: "<<sensor.pclPort << endl;

			cout << endl;
		}
	}

	cout << "#######################################"<< endl << endl;
}



// JUST FOR TESTING PURPOSE //



void ThreadFoo()
{
    // Following code emulates slow initialization.
    std::this_thread::sleep_for(std::chrono::milliseconds(1000));
    VicariosStreamingServer* VicariosStreamingServer = VicariosStreamingServer::GetInstance("192.168.88.76");
    std::cout << VicariosStreamingServer->GetClientIP() << "\n";
}

void ThreadBar()
{
    // Following code emulates slow initialization.
    std::this_thread::sleep_for(std::chrono::milliseconds(1000));
    VicariosStreamingServer* VicariosStreamingServer = VicariosStreamingServer::GetInstance("192.168.88.45");
    std::cout << VicariosStreamingServer->GetClientIP() << "\n";
}

int TestSingleton()
{
    std::cout <<"If you see the same value, then singleton was reused (yay!\n" <<
                "If you see different values, then 2 singletons were created (booo!!)\n\n" <<
                "RESULT:\n";
    std::thread t1(ThreadFoo);
    std::thread t2(ThreadBar);
    t1.join();
    t2.join();

    return 0;
}
