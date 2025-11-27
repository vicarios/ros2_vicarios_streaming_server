#include "vicarios_streaming_server/Sensor.h"
#include "vicarios_streaming_server/Settings.h"

typedef pcl::PointCloud<pcl::PointXYZRGB> pclDataType;
typedef pcl::PointCloud<pcl::PointXYZRGB>::Ptr pclPtr;


Sensor::Sensor(Settings _currSettings)
{
	cout <<"------------Sensor constructor called-----------------" <<endl;

	currSettings = _currSettings;

	cout<<"Sensor "<< currSettings.id <<" is creating its own buffer object"<<endl;
	buffer = new Buffer();

	bRunning = false;
	bStopThread = false;
}

Sensor::~Sensor()
{
	//cout <<"------------Sensor destructor called-----------------" <<endl;

	if(buffer)
		delete buffer;
}

Buffer* Sensor::GetBuffer()
{
	if(buffer == nullptr)
	{
		cout<<"Warning: Sensor::GetBuffer() is returning a nullptr buffer."<<endl;
	}

	return buffer;
}

void Sensor::zedThread(int pc_type, int view, int quality, string serial, int framerate, float depthRange, std::string id, string imageType)
{
	cout << "Inside zedThread for camera: "<<id<<endl;

	Buffer* bufferObj = buffer;

	if(!buffer)
	{
		cout<<"\t[ERROR] ZedThread: bufferObj is null! Returning."<<endl;
		return;
	}

	//Create a ZED camera object & other paramters
	sl::Camera zed;
	sl::InitParameters init_parameters;
	sl::Mat image;
	sl::Mat* ptrPclFromZed =  new sl::Mat; /** This raw pointer need to delete it **/
	sl::VIEW VIEW;
	int serial_no = stoi(serial);

	init_parameters.input.setFromSerialNumber(serial_no);
	cout<<"\tSerial no: "<<serial_no<<endl;

	switch(view)
	{
		case 1:
			VIEW=sl::VIEW::LEFT;
			cout<<"\tview: left"<<endl;
			break;
		case 2:
			VIEW=sl::VIEW::RIGHT;
			cout<<"\tview: right"<<endl;
			break;
		case 3:
			VIEW=sl::VIEW::SIDE_BY_SIDE;
			cout<<"\tview: sbs"<<endl;
			break;
		default:
			cout<<"\tview wasn't set properly"<<endl;
	}

	switch(quality)
	{
		case 1:
			init_parameters.camera_resolution =sl::RESOLUTION::VGA;
			cout<<"\tquality: vga"<<endl;
			break;
		case 2:
			init_parameters.camera_resolution =sl::RESOLUTION::HD720;
			cout<<"\tquality: 720"<<endl;
			break;
		case 3:
			init_parameters.camera_resolution =sl::RESOLUTION::HD1080;
			cout<<"\tquality: 1080"<<endl;
			break;
		default:
			cout<<"\tquality wasn't set properly"<<endl;
	}

	cout<<"\tframerate: "<< framerate << endl;
	init_parameters.camera_fps = framerate;
	init_parameters.coordinate_units = sl::UNIT::METER;
	init_parameters.coordinate_system = sl::COORDINATE_SYSTEM::RIGHT_HANDED_Y_UP;
	init_parameters.depth_mode = sl::DEPTH_MODE::PERFORMANCE;
	cout<<"\tdepth range: "<< depthRange << endl;
	init_parameters.depth_maximum_distance = depthRange;

	cout<<"\tParameters initialised; Opening the sensor with id: " << id<<endl;

	/** Open the camera **/
	sl::ERROR_CODE state = zed.open(init_parameters);
	if (state != sl::ERROR_CODE::SUCCESS)
	{
		cout << "\tZed opening Error " << state << ", for zed with ID : "<<id<< endl;
		return;//ehm should be handled better
	}

	cout<<"\tSensor opened: initializing runtime parameters." << endl;

	sl::Mat depth;
	cv::Mat cvMatImageFromZed, imageToBuffer;


	sl::CameraInformation info = zed.getCameraInformation();
    sl::Resolution image_size = info.camera_configuration.resolution;


	cout<<"\tRuntime paramters initialized. Starting to retrieve data from the sensor..." << endl;

	size_t area = info.camera_configuration.resolution.area();

	cout<<"\tAllocating video and point cloud buffer memory"<<endl;
	bufferObj->allocImageBuffer();
	//todo: this returns an int, maybe convert to bool and check if succeeded
	bufferObj->allocPclBuffer();
	cout<<"\t...done!"<<endl;


	bufferObj->setBuffSize(area);

	sl::Mat slMatImageFromZed;

	if(imageType == "monocular")
	{
		bufferObj->setResolution(image_size.width, image_size.height);
	}
	else if(imageType == "stereo")
	{
		slMatImageFromZed = sl::Mat(image_size.width, image_size.height, sl::MAT_TYPE::U8_C4);
		bufferObj->setResolution(2*image_size.width, image_size.height);
	}

	bRunning = true;
	while (bRunning)
	{
		//A new image is available if grab() returns ERROR_CODE::SUCCESS
		if (zed.grab() == sl::ERROR_CODE::SUCCESS)
		{
			//cout<<"RETRIEVE IMAGE..."<<endl;
			zed.retrieveImage(slMatImageFromZed, VIEW);
			//cout<<"DONE!"<<endl;
			sl::Mat& input = slMatImageFromZed;

			int cv_type = -1;
			switch (input.getDataType())
			{
				case sl::MAT_TYPE::F32_C1: cv_type = CV_32FC1; break;
				case sl::MAT_TYPE::F32_C2: cv_type = CV_32FC2; break;
				case sl::MAT_TYPE::F32_C3: cv_type = CV_32FC3; break;
				case sl::MAT_TYPE::F32_C4: cv_type = CV_32FC4; break;
				case sl::MAT_TYPE::U8_C1: cv_type = CV_8UC1; break;
				case sl::MAT_TYPE::U8_C2: cv_type = CV_8UC2; break;
				case sl::MAT_TYPE::U8_C3: cv_type = CV_8UC3; break;
				case sl::MAT_TYPE::U8_C4: cv_type = CV_8UC4; break;
				default: break;
			}
			cvMatImageFromZed = cv::Mat(input.getHeight(), input.getWidth(), cv_type, input.getPtr<sl::uchar1>(sl::MEM::CPU));
			cvtColor(cvMatImageFromZed, imageToBuffer, cv::COLOR_BGRA2BGR);

			//cout<<"sensor thread about to writeImage Buffer..."<<endl;
			bufferObj->writeImageBuffer(imageToBuffer);
			//cout<<"sensor thread about to writeImage Buffer...DONE!!!"<<endl;

			// For pcl
			switch(pc_type)
			{
				case 1:
					zed.retrieveMeasure(*ptrPclFromZed, sl::MEASURE::XYZ);
					break;
				case 2:
					zed.retrieveMeasure(*ptrPclFromZed, sl::MEASURE::XYZRGBA);
					break;
				default:
					cout << "\trequested point cloud type (pc_type) is not valid!"<<endl;
					break;
			}
			//cout<<"gonna writepcl Buffer..."<<endl;
			bufferObj->writeZedPclBuffer(ptrPclFromZed, area);
			//cout<<"gonna writepcl Buffer...done!"<<endl;

			if(this->bStopThread)
			{
				this->bRunning = false;
				//VideoConnection = false; // Do we need this now?
				cout << "\tzed thread stopped!" << endl;
			}

		}
		else
		{
			cout << "\t[ERROR] Zed grab runtime failure;" << endl;
			this->bRunning = false;
		}
	}


	zed.close();
	cout << "\tZED camera has been closed." << endl;

	bufferObj->deallocImageBuffer(); /** Raw ptrs need deallocation ; not share ptr which is used for pcl **/
	bufferObj->deallocPclBuffer();
	bRunning = false;

	delete(ptrPclFromZed);
}


/** join wrapper which also checks if the thread exists, and can be joined **/
bool Sensor::joinSensor()
{
	if(!SensorThreadPtr)
	{
		cout << "sensor thread is not initialized"<< endl;
		return false;
	}
	if(SensorThreadPtr->joinable())
	{
		cout << "sensor thread is joinable"<< endl;
		SensorThreadPtr->join();
		return true;
	}
	cout << "sensor thread is not joinable "<<endl;
	return false;
}

// TODO: these things should be moved, there's a lot of back and forth
/*int Sensor::getSensorIndex(string _id)
{
	return Buffer::GetSensorIndex(id);
}*/

void Sensor::startZedThread()
{
	cout <<"Gonna start zed thread for ID: "<< currSettings.id <<endl;
	SensorThreadPtr = new std::thread(&Sensor::zedThread, this, currSettings.pc_type, currSettings.view, currSettings.quality, currSettings.serial, currSettings.framerate, currSettings.depthRange, currSettings.id, currSettings.imageType);
}

/** This function convert a RGBA color packed into a packed RGBA PCL compatible format* */
inline float Sensor::convertColor(float colorIn)
{
	uint32_t color_uint = *(uint32_t *) & colorIn;
	unsigned char *color_uchar = (unsigned char *) &color_uint;
	color_uint = ((uint32_t) color_uchar[0] << 16 | (uint32_t) color_uchar[1] << 8 | (uint32_t) color_uchar[2]);
	return *reinterpret_cast<float *> (&color_uint);
}

void Sensor::stopSensorThread()
{
	cout <<"Gonna close sensor thread for: "<<currSettings.id<<endl;

	//stopSensor();
	joinSensor();

	if(SensorThreadPtr)
	{
		delete SensorThreadPtr;
		SensorThreadPtr = nullptr;
		bStopThread = false;
		cout<<"sensor thread deleted for id: "<<currSettings.id<<endl;
	}
	else
	{
		cout<<"sensor thread not deleted for id: "<<currSettings.id<<endl;
	}
}

void Sensor::realSenseThread(int pc_type, int view, int quality, string serial, int framerate, float depthRange, std::string id, int pclPort)
{
	cout << "Inside realsense thread of id: "<<id<<endl;
	Buffer* bufferObj = buffer;

	int rs_width, rs_height, rs_video_width, rs_video_height;
	rs2::config realSenseConfig;

	rs2::context ctx;
	// Create a Pipeline - this serves as a top-level API for streaming and processing frames
	rs2::pipeline pipe(ctx);
	rs2::pointcloud pclFromRealSense;

	pcl::PointCloud<pcl::PointXYZRGB>::Ptr pclPointer;

	switch(quality)
	{
		case 1:
			cout<<"\tsetting low quality" <<endl;
			rs_width = 640;
			rs_height = 480;
			rs_video_width = 640;
			rs_video_height  = 480;
			break;

		case 2:
			cout<<"\tsetting medium quality" <<endl;
			rs_width = 848;
			rs_height = 480;
			//rs_width = 1280;
			//rs_height = 720;
			rs_video_width = 1280;
			rs_video_height = 720;
			break;

		case 3:
			cout<<"\tsetting high quality" <<endl;
			rs_width = 1280;
			rs_height = 720;
			rs_video_width = 1920;
			rs_video_height = 1080;
			break;

		default :
	    	cout<<"\tsetting default quality, which is low" <<endl;
			rs_width = 640;
			rs_height = 480;
			rs_video_width = 640;
			rs_video_height  = 480;
			break;
	}

	realSenseConfig.enable_device(serial);
	cout<<"\tquality assigned to realsense video: "<<rs_video_width<<" * "<< rs_video_height <<endl;
	cout<<"\tquality assigned to realsense pcl: "<<rs_width<<" * "<<rs_height<<endl;
	bufferObj->setResolution(rs_video_width, rs_video_height);

	realSenseConfig.enable_stream(RS2_STREAM_COLOR, rs_video_width, rs_video_height, RS2_FORMAT_BGR8, framerate);
	//realSenseConfig.enable_stream(RS2_STREAM_INFRARED, rs_width, rs_height, RS2_FORMAT_Y8, framerate);

	if(RS_WITH_DEPTH)
		realSenseConfig.enable_stream(RS2_STREAM_DEPTH, rs_width, rs_height, RS2_FORMAT_Z16, framerate);

	rs2::pipeline_profile selection = pipe.start(realSenseConfig);
	rs2::device selected_device = selection.get_device();
	//auto depth_sensor = selected_device.first<rs2::depth_sensor>();

	/**
	// I have no idead, what the following 10 lines does. Ask yonas, they are here cuz they were used in old version by Yonas
	if (depth_sensor.supports(RS2_OPTION_EMITTER_ENABLED)) {
		depth_sensor.set_option(RS2_OPTION_EMITTER_ENABLED, 1.f); // Enable emitter
		depth_sensor.set_option(RS2_OPTION_EMITTER_ENABLED, 0.f); // Disable emitter
    }

	if (depth_sensor.supports(RS2_OPTION_LASER_POWER)) {
		// Query min and max values:
		auto range = depth_sensor.get_option_range(RS2_OPTION_LASER_POWER);
		depth_sensor.set_option(RS2_OPTION_LASER_POWER, range.max); // Set max power
		depth_sensor.set_option(RS2_OPTION_LASER_POWER, 0.f); // Disable laser
	}
	**/

	bufferObj->allocImageBuffer();

	if(RS_WITH_DEPTH)
		bufferObj->allocPclBuffer();

	bRunning = true; // bRunning is static memeber hence its life will exist beyond the life of an sensor  object

	/** This raw pointer need to delete it **/
	rs2::points* pclPoints = new rs2::points;

	bool disconnected = false;

	ctx.set_devices_changed_callback([&](rs2::event_information& info)
	{
		if (info.was_removed(selected_device))
		{
			std::cout << "RealSense device was removed";
			disconnected = true;
		}
	});

	while (bRunning)
	{
		try
		{
			if(!disconnected)
			{
				rs2::frameset frames = pipe.wait_for_frames();
				rs2::frame imageFromRealSense = frames.get_color_frame();
				//auto depthFromRealSense = frames.get_depth_frame();

		        //float width = depthFromRealSense.get_width();
		        //float height = depthFromRealSense.get_height();

				cv::Mat imageToBuffer(cv::Size(imageFromRealSense.as<rs2::video_frame>().get_width(),imageFromRealSense.as<rs2::video_frame>().get_height()), CV_8UC3, (void*)imageFromRealSense.get_data(), cv::Mat::AUTO_STEP);
				bufferObj->writeImageBuffer(imageToBuffer);


				if(RS_WITH_DEPTH)
				{
					auto depthFromRealSense = frames.get_depth_frame();
					pclFromRealSense.map_to(imageFromRealSense);
			        *pclPoints = pclFromRealSense.calculate(depthFromRealSense);
			        bufferObj->writeRealSensePclBuffer(pclPoints, imageFromRealSense);
				}
			}
		}
		catch (const rs2::camera_disconnected_error& e)
		{
		    cerr << "Realsense camera was disconnected! Please connect it back" << endl;
			disconnected = true;
		    // wait for connect event
		}
		// continue with more general cases
		catch (const rs2::recoverable_error& e)
		{
		    cerr << "Realsense Operation failed, please try again" << endl;
		}
		// you can also catch "anything else" raised from the library by catching rs2::error
		catch (const rs2::error& e)
		{
		    std::cerr << "RealSense error calling " << e.get_failed_function() << "(" << e.get_failed_args() << "):\n    " << e.what() << std::endl;
		}


		if(this->bStopThread)
		{
			this->bRunning = false;
			cout << "real sense thread stopped!" << endl;
		}
	}
	bufferObj->deallocImageBuffer(); // Raw ptrs need deallocation ; not share ptr which is used for pcl

}

void Sensor::startRealSenseThread()
{
	cout <<"Gonna start real-sense thread for ID: "<< currSettings.id <<endl;
	SensorThreadPtr = new std::thread(&Sensor::realSenseThread, this, currSettings.pc_type, currSettings.view, currSettings.quality, currSettings.serial, currSettings.framerate, currSettings.depthRange, currSettings.id, currSettings.pclPort);
}

void Sensor::startThermalCamThread()
{
	cout <<"Gonna start thermal camera thread for ID: "<< currSettings.id <<endl;
	SensorThreadPtr = new std::thread(&Sensor::thermalCamThread, this, currSettings.id);
}

void Sensor::StartUSBCameraThread()
{
	cout <<"Gonna start USB camera thread for ID: "<< currSettings.id <<endl;
	SensorThreadPtr = new std::thread(&Sensor::USBCameraThread, this, 640, 480);
}

bool Sensor::isItRunning()
{
	return bRunning;
}

// todo: re-write this one, we can just check if the string starts with ZED, or contains ZED
bool Sensor::isItZed()
{
	return currSettings.isItZed;
	/*
	if(id == "ZED_MINI")
	{
		return true;
	}
	else
	{
		for(int i=0; i<10; i++)
		{
			if(currSettings.id == "ZED_"+std::to_string(i))
				return true;
		}
		return false;
	}*/
}

// todo: re-write this one, we can just check if the string starts with RS, or contains RS
bool Sensor::isItRS()
{

	return currSettings.isItRS;/*
	for(int i=0; i<10; i++)
	{
		if(currSettings.id == "RS_"+std::to_string(i))
		{
			return true;
		}
	}
	return false;*/
}

bool Sensor::IsUSBCamera()
{
	return currSettings.isUSBCam;
}

bool Sensor::isThermalCam()
{
        return currSettings.isThermalCam;
}
void Sensor::startSensor()
{
	if(!isItRunning())
	{
		if(isItZed())
		{
			this->startZedThread(); //without this-> it will cause segfault error;
		}
		else if(isItRS())
		{
			this->startRealSenseThread();
		}
		else if(IsUSBCamera())
		{
			this->StartUSBCameraThread();
		}
                else if(isThermalCam())
		{
			this->startThermalCamThread();
		}
                /*else if(sensor_id == "Endoscopic_Cam")
		{
			this->StartUSBCameraThread("Teslong_Camera", 640, 480); // just random values for now...
		}*/
		else
		{
			cout<<"======= Required to start invalid sensor thread, ID was " << currSettings.id << "======="<<endl;
		}
	}
	else
	{
		cout<<"======= Sensor ID " << currSettings.id << " is already running ======="<<endl;
	}
}

void Sensor::Stop()
{
	stopSensor();
	StopThread();
}

void Sensor::StopThread()
{
	stopSensorThread(); //without this-> it will cause segfault error;
}

void Sensor::stopSensor()
{
	/*if(bRunning)
	{*/
		bStopThread = true;
	//}
}


void Sensor::thermalCamThread(std::string id)
{
	cout << "Inside thermalCam thread"<<endl;
	Buffer* bufferObj = buffer;

	int maxCamNo=stoi(bufferObj->GetStdoutFromCommand("v4l2-ctl --list-devices | grep '/dev' | wc -l"));
	string cameraName = "FLIR_Ex-Series";
	int camIdx;
	cv::VideoCapture cam;
	cv::Mat imageToBuffer;
	bool breakloop=true;
	int i=0;

	/**We are finding the path of thermal camera **/
	while (breakloop)
	{
		string command= "udevadm info --query=all /dev/video" +std::to_string(i)+ " |  grep 'ID_MODEL=FLIR_Ex-Series'| grep -o 'FLIR_Ex-Series'";
		string returnString = bufferObj->GetStdoutFromCommand(command);
		int a = cameraName.compare(returnString);
		cout<<"return : "<< returnString << "a : "<< a <<"i : "<<i<<endl;
		if(a==-1)
		{
			cout << "trying to open the camera"<< endl;
			camIdx=i;
			string path="/dev/video"+std::to_string(i);
			cout<<"path of thermal camera: "<<path<<endl;
			cam.open(path);
			//cout << "The command  is : "<< command << endl;
			breakloop=false;
		}
		i++;
	}

	int width = 320;
	int height = 240;
	bufferObj->allocImageBuffer();
	cout<<"memeory allocated for thermal video buffer: "<<endl;
	bufferObj->setResolution(width, height);
	cout<<"Assigning the video resolution of thermal camera in video buffer"<<endl;

	bRunning = true;
	while (bRunning)
	{
		if(cam.isOpened())
		{
			cam >> imageToBuffer;
			bufferObj->writeImageBuffer(imageToBuffer);
		}
		else
		{
			cout << "Error opening thermal video stream or not connected" << endl;
			cout << "Sleeping for 1 secs..." <<endl;
			std::this_thread::sleep_for(std::chrono::milliseconds(1000));
		}

		if(this->bStopThread)
		{
			this->bRunning = false;
			cout << "thermal camera is stopped" << endl;
		}
	}
}

void Sensor::USBCameraThread(int _width, int _height)
{
	const int width = _width;
	const int height = _height;
	const string cameraName = currSettings.id;

	cout << "Starting " << cameraName << " thread"<<endl;

	Buffer* bufferObj = buffer;

	if(!buffer)
	{
		cout<<"\t[ERROR] USB Camera Thread: bufferObj is null! Returning."<<endl;
		return;
	}

	cv::Mat imageToBuffer;
	const string cameraPath = currSettings.usbCameraPath;

	cv::VideoCapture cap;
	bool bIsOpen = false;

	/*bIsOpen = cap.open(cameraPath);
	if(bIsOpen)
	{
		cap.set(cv::CAP_PROP_FRAME_WIDTH, width);
		cap.set(cv::CAP_PROP_FRAME_HEIGHT, height);
	}*/

	bufferObj->allocImageBuffer();

	bufferObj->setResolution(width, height);
	cout<<"Assigning the video resolution of " << cameraName << " camera in video buffer"<<endl;

	const int MAX_TRIES = 3;
	int restart_tries = 0;

	bRunning = true;
	bStopThread = false;
	while (!bStopThread)
	{
		// try to open capture if closed
		if(!bIsOpen)
		{
			try
			{
			  	bIsOpen = cap.open(cameraPath);
			}
			catch( cv::Exception& e )
			{
			    const char* err_msg = e.what();
			    std::cout << "OPENCV exception caught while opening camera path: " << err_msg << std::endl;
			}

			if(bIsOpen)
			{
				cap.set(cv::CAP_PROP_FRAME_WIDTH, width);
				cap.set(cv::CAP_PROP_FRAME_HEIGHT, height);
			}
		}

		bool bGrabSuccess = false;

		// if capture is open and grab succeeds,
		// update image buffer
		if(bIsOpen)
		{
			try
			{
				bGrabSuccess = cap.grab();

				if(bGrabSuccess)
			   		cap >> imageToBuffer;
			}
			catch( cv::Exception& e )
			{
			    const char* err_msg = e.what();
			    std::cout << "OPENCV exception caught: " << err_msg << std::endl;
			}
		}

		if(bGrabSuccess)
		{
			bufferObj->writeImageBuffer(imageToBuffer);
		}
		else
		{
			cout << "Error opening or reading from " << cameraName << "Sleeping for 2.5 secs..." << endl;
			std::this_thread::sleep_for(std::chrono::milliseconds(2500));
			restart_tries++;

			cap.release();
			bIsOpen = false;


			if(restart_tries >= MAX_TRIES)
			{
				//todo: might be useful to setup some callbacks,
				// so that when something bad happens all the signaled entities can act accordingly
				stopSensor();
			}
		}
	}

	if(cap.isOpened())
		cap.release();

	cout << cameraName << " camera video thread has been stopped" << endl;

	bufferObj->NotifyOnClose();
	//bufferObj->deallocImageBuffer();
}
