#include "vicarios_streaming_server/Streamer.h"
#include "vicarios_streaming_server/Sensor.h"
#include "vicarios_streaming_server/AsyncPCServer.h"
#include "vicarios_streaming_server/Settings.h"

#include <opencv2/opencv.hpp>

#include <boost/asio.hpp>

#include <pcl/filters/crop_box.h>
#include <pcl/compression/octree_pointcloud_compression.h>
#include <pcl/cloud_codec_v2/point_cloud_codec_v2.h>

/*extern "C"
{
	#include "mic.h"
}*/

#include <chrono>


typedef pcl::PointCloud<pcl::PointXYZRGB> pclDataType;
typedef pcl::PointCloud<pcl::PointXYZRGB>::Ptr pclPtr;

Streamer::Streamer(Settings _currSettings, Sensor* _sensor)
{
	currSettings = _currSettings;
	sensorObj = _sensor;

	std::cout <<"------------Streamer constructor called-----------------" <<std::endl;

	//std::cout <<"------------ streamSelector: " << streamSelector<<std::endl;
}

Streamer::Streamer(std::string _id, int _streamSelector)
{
	currSettings.id = _id;
	currSettings.stream = _streamSelector;
}

Streamer::~Streamer()
{
	std::cout <<"------------Streamer destructor called-----------------" <<std::endl;

	// streamer is no longer handling Sensor objects existance, which is now VicariosStreamingServer's duty
	/*if(sensorObj)
		delete sensorObj;*/
}

void Streamer::videoStreamer(string bitrate, string ip, int videoPort, string id, string imageType, int framerate, Buffer* buffer)
{
	std::cout<<"Inside videoStreamThread for ID: "<<id<<std::endl;
	buffObj = buffer;

	if(!buffObj)
	{
		cout<<"\tBUFFER OBJECT INVALID! videoStreamer cannot be started." <<endl;
		return;
	}

	std::cout<<"\t- client IP "<<ip<<std::endl;
	std::cout<<"\t- port: "<<std::to_string(videoPort)<<std::endl;
	std::cout<<"\t- bitrate: "<<bitrate<< std::endl;
	
	//get resolution
	std::pair<int, int> resolution = buffObj->getResolution();
	

	string GstCom;

    /*GstCom = "appsrc ! nvvidconv flip-method=2 ! nvv4l2h264enc control-rate=1 ";
    GstCom += "bitrate=";
    GstCom += bitrate;
    GstCom += " ! h264parse ! rtph264pay pt=96 config-interval=1 ";
    GstCom += "! udpsink host=";
    GstCom += ip;
    GstCom += " port=";
    GstCom += std::to_string(videoPort);
    GstCom += " sync=false async=false";*/
    
   /* GstCom = "appsrc ! videoconvert !";
    GstCom += "nvvidconv !  video/x-raw(memory:NVMM)!";
    GstCom += "nvv4l2h264enc ";
    GstCom += "bitrate=";
    GstCom += bitrate;
    GstCom += " vbv-size=450000 insert-sps-pps=true ! h264parse  ! rtph264pay config-interval=1 pt=96 ";
    GstCom += "! udpsink host=";
    GstCom += ip;
    GstCom += " port=";
    GstCom += std::to_string(videoPort);
    GstCom += " sync=false async=false";*/
	
 	GstCom = "appsrc ! video/x-raw, format=BGR  ! queue ! videoconvert ! ";
	GstCom += "video/x-raw,format=BGRx ! nvvidconv !";
	GstCom += "nvv4l2h264enc control-rate=1 bitrate=";
	GstCom += bitrate;
	GstCom += " insert-sps-pps=true vbv-size=20000 ! ";
	GstCom += "h264parse ! rtph264pay config-interval=1 pt=96 ! ";
	GstCom += "udpsink host=";
	GstCom += ip;
	GstCom += " port=";
	GstCom += std::to_string(videoPort);
	GstCom += " sync=false async=false";
	


	

	std::cout << "\t- resolution: "<<resolution.first << " x "<<resolution.second << std::endl;
	std::cout << "\t- framerate: "<<framerate << std::endl;

	cv::VideoWriter writer(GstCom, cv::CAP_GSTREAMER, framerate, cv::Size(resolution.first, resolution.second), true);

	cv::Mat imageFromBuffer;

	bVideoRunning = true;

	//std::cout<<"\tStart of videoStreamerThread: bVideoRunning: "<<bVideoRunning<<std::endl;
	//std::cout<<"Start of  videoStreamerThread: bStopVideoThread: "<<bStopVideoThread<<std::endl;

	while(bVideoRunning)
	{
		//std::cout << " reading from buffer..." <<std::endl;
		imageFromBuffer = buffObj->readImageBuffer();
		//std::cout << " reading from buffer...DONE" <<std::endl;

		if(imageFromBuffer.empty())
		{
			std::cout<<"Video streamer just retrieved an empty image from the video buffer"<<std::endl;
			cout << "Sleeping for 2 seconds..." <<endl;
			std::this_thread::sleep_for(std::chrono::milliseconds(2000));
			//exit(EXIT_FAILURE);
		}
		else
		{
			if (!writer.isOpened())
			{
				std::cout << "[EXIT_FAILURE]: OpenCV writer could not open properly!" <<std::endl;
				exit(EXIT_FAILURE);
			}
			else
			{
				try
				{
					writer << imageFromBuffer;
				}
				catch( cv::Exception& e )
				{
				    const char* err_msg = e.what();
				    std::cout << "OPENCV exception caught by writer: " << err_msg << std::endl;
				}
			}
		}

		// was Stop() called?
		if(bStopVideoThread)
		{
			std::cout<<"Stream Stop was called for videoStreamerThread with id: "<<id<<std::endl;
			bVideoRunning = false;
		}
		//std::cout<< "inside end of videoStreamThread " <<std::endl;
	}

	cout<<"RELEASING OPENCV WRITER"<<endl;
	writer.release();

	// Streamer is not stopping the sensor thread, since other streams could be using it (e.g. point cloud stopping, but video still need access to sensor thread data)
	/*if(sensorObj->isItRunning())
	{
		sensorObj->Stop();
	}*/
}

bool Streamer::stopVideo()
{
	if(bVideoRunning)
	{
		bStopVideoThread = true;
		return true;
	}
	else
		return false;
}

bool Streamer::joinVideo()
{
	if(!videoStreamThreadPtr)
	{
		std::cout << "video streaming thread is not initialized" << std::endl;
		return false;
	}
	if(videoStreamThreadPtr->joinable())
	{
		videoStreamThreadPtr->join();
		return true;
	}
	std::cout << "video streaming thread is not joinable" << std::endl;
	return false;
}


void Streamer::stopVideoStreamThread()
{
	stopVideo();
	joinVideo();

	if(videoStreamThreadPtr)
	{
		delete (videoStreamThreadPtr);
		videoStreamThreadPtr = nullptr;
		std::cout<<"Deleted video streaming thread with id: "<<currSettings.id<<std::endl;
		bStopVideoThread = false;
	}

}

void Streamer::startVideoStreamThread()
{
	std::cout <<"Gonna start video streaming thread for camera with ID: "<<currSettings.id<< std::endl;
	videoStreamThreadPtr = new std::thread(&Streamer::videoStreamer, this, currSettings.bitrate, currSettings.ip, currSettings.videoPort, currSettings.id, currSettings.imageType, currSettings.framerate, sensorObj->GetBuffer());
}

std::string Streamer::stopPclStreamThread()
{
	stopPcl();
	joinPcl();

	if(pclStreamThreadPtr)
	{
		delete (pclStreamThreadPtr);
		pclStreamThreadPtr = nullptr;
		std::cout<<"Deleted pcl streamig thread with ID: "<<currSettings.id<<std::endl;
		bStopPclThread = false;

		return "Stream stopped.";
	}
}


pcl::PointCloud<pcl::PointXYZRGB>::Ptr Streamer::GrabPointCloud()
{
	pcl::PointCloud<pcl::PointXYZRGB>::Ptr filteredCloud(new pcl::PointCloud<pcl::PointXYZRGB>);
	pcl::PointCloud<pcl::PointXYZRGB>::Ptr pclFromBuff(new pcl::PointCloud<pcl::PointXYZRGB>);

	if(buffObj)
	{
		buffObj->readPclBuffer(pclFromBuff);

		// we could move this to sensor thread or buffer maybe?
		pcl::CropBox<pcl::PointXYZRGB> boxFilter;
		boxFilter.setMin(Eigen::Vector4f(-x_off, -y_off, -z_off, 1.0));
		boxFilter.setMax(Eigen::Vector4f(x_off, y_off, z_off, 1.0));
		boxFilter.setTranslation(Eigen::Vector3f(pos_x, pos_y, pos_z));
		boxFilter.setInputCloud(pclFromBuff);
		boxFilter.filter(*filteredCloud);
	}

	return filteredCloud;
}

void Streamer::pclStreamer_async(int pclPort, string id, Buffer* buffer)
{
	buffObj = buffer;

	if(!buffObj)
	{
		cout<<"pclStreamer_async trying to start with nullptr buffer! Returning without starting server."<<endl;
		return;
	}


	std::cout<<"Starting pclStreamer_async for id: "<<id<<std::endl;

	PCAsyncServerRunner* Server = new PCAsyncServerRunner(pclPort, this);

	if(Server)
	{
		bPclRunning = true;

		std::unique_lock<std::mutex> lock(PointCloudStreamingMutex);
		StopCalled.wait(lock);

		Server->Shutdown();
		delete Server;

		std::cout<<"stop was called for pcl streamer thread with ID: "<<id<<std::endl;
		bPclRunning = false;
	}
	else
	{
		std::cout<<"cannot create async server for pcl streamer thread with ID: "<<id<<std::endl;
	}

	/*if(sensorObj->isItRunning())
	{
		sensorObj->Stop();

	}*/

}



void Streamer::pclStreamer(int pclPort, string id, Buffer* buffer)
{
	std::cout<<"Inside pclStreamThread for id: "<<id<<std::endl;

	buffObj = buffer;

	pcl::io::compression_Profiles_e compressionProfile = pcl::io::MED_RES_ONLINE_COMPRESSION_WITH_COLOR;
	pcl::io::OctreePointCloudCodecV2<pcl::PointXYZRGB> OctreePointCloudEncoder(compressionProfile, false);

	boost::asio::ip::tcp::iostream socketStream;
	boost::asio::io_service io_service;
	boost::asio::ip::tcp::endpoint endpoint(boost::asio::ip::tcp::v4(), pclPort);
	std::stringstream compressedPcl;

	boost::asio::ip::tcp::acceptor acceptor(io_service, endpoint);//listen for new connection
	std::cout << "Waiting for connection on port : "<<pclPort<< std::endl;
	acceptor.accept(*socketStream.rdbuf());
	std::cout << "Connected on port : "<<pclPort<<std::endl;
	bool ServerConnection = true;

	pcl::PointCloud<pcl::PointXYZRGB>::Ptr ptr_local(new pcl::PointCloud<pcl::PointXYZRGB>);
	pcl::PointCloud<pcl::PointXYZRGB>::Ptr pclFromBuff(new pcl::PointCloud<pcl::PointXYZRGB>);

	bPclRunning = true;

	std::cout<<"pcl streaming thread, bPclRunning: "<<bPclRunning<<" & ID is: "<<id<<std::endl;

	while(bPclRunning && ServerConnection)
	{
		std::stringstream().swap(compressedPcl);
		buffObj->readPclBuffer(pclFromBuff);

		pcl::CropBox<pcl::PointXYZRGB> boxFilter;
		boxFilter.setMin(Eigen::Vector4f(-x_off, -y_off, -z_off, 1.0));
		boxFilter.setMax(Eigen::Vector4f(x_off, y_off, z_off, 1.0));
		boxFilter.setTranslation(Eigen::Vector3f(pos_x, pos_y, pos_z));
		boxFilter.setInputCloud(pclFromBuff);
		boxFilter.filter(*ptr_local);

		//if(ptr_local->size() != 0) {
		if(ptr_local->size() > 1000)
		{
			auto t2 = std::chrono::high_resolution_clock::now();
			OctreePointCloudEncoder.encodePointCloud(ptr_local, compressedPcl);
			auto t3 = std::chrono::high_resolution_clock::now();

			auto t4 = std::chrono::high_resolution_clock::now();
			socketStream<<compressedPcl.str();
			auto t5 = std::chrono::high_resolution_clock::now();

			auto t6 = std::chrono::high_resolution_clock::now();
			socketStream<<std::flush;
			compressedPcl.str().clear();
			ptr_local->clear();

			//OctreePointCloudEncoder.deleteTree();

			auto t7 = std::chrono::high_resolution_clock::now();

			auto durationOfEncoder = std::chrono::duration_cast<std::chrono::milliseconds>( t3 - t2 ).count();
			auto durationOfstreaming = std::chrono::duration_cast<std::chrono::milliseconds>( t5 - t4 ).count();
			auto durationOfClearing = std::chrono::duration_cast<std::chrono::milliseconds>( t7 - t6 ).count();

			//std::cout << "streamer thread: time to encode: "<<durationOfEncoder<<std::endl;
			//std::cout << "streamer thread: durationOfstreaming: "<<durationOfstreaming<<std::endl;
			//std::cout << "streamer thread: durationOfClearing: "<<durationOfClearing<<std::endl;

		}
		else
		{
			//std::cout<<"pclStreamerThhread: pcl from buff is empty"<<std::endl;
		}

		// was Stop() called?
		if(bStopPclThread)
		{
			std::cout<<"stop was called for pcl streamer thread with ID: "<<id<<std::endl;
			bPclRunning = false;
		}
	}

	// not handled by streamer anymore
	/*if(sensorObj->isItRunning())
	{
		sensorObj->Stop();
	}*/
}

bool Streamer::stopPcl()
{
	if(bPclRunning)
	{
		bStopPclThread = true;
		bPclRunning = false;
		StopCalled.notify_one();//DM
		return true;
	}
	else
		return false;
}

bool Streamer::joinPcl()
{
	if(!pclStreamThreadPtr)
	{
		std::cout << "Pcl streaming thread is not initialized" << std::endl;
		return false;
	}
	if(pclStreamThreadPtr->joinable())
	{
		pclStreamThreadPtr->join();
		return true;
	}
	std::cout << "Pcl streaming thread is not joinable" << std::endl;
	return false;
}


void Streamer::startPclStreamThread()
{
	std::cout <<"Gonna start pcl streaming thread for :"<<currSettings.id<<std::endl;

	if(sensorObj)
	{
		if(USE_ASYNC)
			pclStreamThreadPtr = new std::thread(&Streamer::pclStreamer_async, this, currSettings.pclPort, currSettings.id, sensorObj->GetBuffer());
		else
			pclStreamThreadPtr = new std::thread(&Streamer::pclStreamer, this, currSettings.pclPort, currSettings.id, sensorObj->GetBuffer());
	}
}

std::string Streamer::startStream()
{
	std::cout<<"Starting a new streamer"<<std::endl;

	//TODO: should check if sensor is already running and in that case just point to that object instead of creating a new one

	if(!sensorObj)
	{
		cout << "[WARNING] Sensor Object does not exist in streamer for camera: "<<currSettings.id<<"! Creating one."<<endl;
		sensorObj = new Sensor(currSettings);
	}

	//std::cout<<"Setting up Sensor parameters"<<std::endl;

	// TODO: not so sure about this thing, let's skip the check and start the thread anyway!
	if(currSettings.newParameters || true)
	{
		//std::cout<<"changed..."<<std::endl;
		if(sensorObj->isItRunning())
		{
			//std::cout<<"Sensor is already running; will stop it and open again with new parameters"<<std::endl;


			/*sensorObj->StopThread();

			// todo: join, wait until done, instead of sleep?
			while(sensorObj->isItRunning())
			{
				std::cout << "sleeping for 1 secs so that sensor is closed properly"<<std::endl;
				std::this_thread::sleep_for(std::chrono::milliseconds(1000));
			}
			std::cout<<"sensor closed properly; Gonna open it with new parameters..."<<std::endl;
			sensorObj->startSensor();*/
		}
		else
		{
			std::cout<<"sensor isn't running; will start it now!"<<std::endl;
			sensorObj->startSensor();
		}
	}
	else
	{
		std::cout<<"remain the same..."<<std::endl;
	}


	// todo: wait for a signal or something similar instead?
	while(!sensorObj->isItRunning())
	{
		std::cout << "Sleeping till the sensor is running" <<std::endl;
		std::this_thread::sleep_for(std::chrono::milliseconds(1000)); // Also, this sleep has to be replaced by a condition variable; which should indicate if there is a image in the buffer;
	} //Why do we need this? If the sensor is not running? There won't be any info on reslution which is needd

	std::cout<<"Streamer says: "<<std::endl;

	switch(currSettings.stream)
	{ // Later use enums for this switch
		case Settings::VIDEO_STREAM:
			std::cout<<"video stream started"<<std::endl;
			startVideoStreamThread();
			bIsRunning = true;
			break;

		case Settings::PCL_STREAM:
			std::cout<<"pcl stream started"<<std::endl;
			startPclStreamThread();
			bIsRunning = true;
			break;

		case Settings::COMBINED_STREAM:
			std::cout<<"combined stream started"<<std::endl;
			startVideoStreamThread();
			startPclStreamThread();
			bIsRunning = true;
			break;
	}
	return "This is a reminder to send a proper status";
}


std::string Streamer::stopAudioStreamProcess()
{
	// TODO: if and when moving code here, check this twice, or more
	/*if (micStreamingOff() == 0)
	{
		std::cout << "Mic Turned Off" << std::endl;
		return "success";
	}
	else
	{
		std::cout << "Mic Turn Off Failed" << std::endl;
		return "failure";
	}*/

	return "failure";
}

std::string Streamer::stopStream()
{
	std::cout<<"Stopping streamer:"<<std::endl;
	string return_status="return status not set";
	switch(currSettings.stream)
	{ // Later use enums for this switch
		case 1:
			std::cout<<"request to stop video stream"<<std::endl;
			stopVideoStreamThread();
			break;
		case 2:
			std::cout<<"request to stop pcl stream"<<std::endl;
			return_status = stopPclStreamThread();
			break;
		case 3:
			std::cout<<"request to stop audio stream"<<std::endl;
			return_status = stopAudioStreamProcess();
			break;
		case 4:
			std::cout<<"request to stop combined stream"<<std::endl;
			return_status = stopPclStreamThread();
			stopVideoStreamThread();
			break;
		default:
			std::cout<<"ask the client to send 1, 2, 3 no other values"<<std::endl;
			break;
	}

	bIsRunning = false;
	return return_status;
}
