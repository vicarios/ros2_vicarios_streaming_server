#pragma once

#include <iostream>
#include <string>
#include <stdlib.h>

#include <mutex>
#include <condition_variable>

#include <librealsense2/rs.hpp>
#include <sl/Camera.hpp>

#include <pcl/point_cloud.h>
#include <pcl/point_types.h>

#include <opencv2/opencv.hpp>


using namespace std;

class Buffer
{

private:
	typedef pcl::PointCloud<pcl::PointXYZRGB> pclDataType;
	typedef pcl::PointCloud<pcl::PointXYZRGB>::Ptr pclPtr;
	typedef cv::Mat* imgPtr;

	/** For Video**/
	std::pair<int, int> videoResolution;

	std::mutex _VideoMutex;
	std::condition_variable _VideoCond;
	cv::Mat* imageBuff = nullptr;

	std::mutex _PclMutex;
	std::condition_variable filteredPointCloudCond;
	pclPtr pclBuff;
	bool bPointCloudBusy = false;

	float convertColor(float colorIn);

public:
	Buffer();
	~Buffer();

	/** API's for sensor thread for pcl streaming **/
	int allocPclBuffer();
	void setBuffSize(size_t area1);
	void writeZedPclBuffer(sl::Mat* zedPcl, size_t area);
	std::tuple<int, int, int> RGB_Texture(rs2::video_frame texture, rs2::texture_coordinate Texture_XY);
	void writeRealSensePclBuffer(rs2::points* points, const rs2::video_frame color);
	void deallocPclBuffer();

	/** API's for pcl streamer thread **/
	bool PointCloudBusy();
	pclPtr getPclBufferPtr();
	void readPclBuffer(pclPtr pclPtrFromStreamer);

	/** API's for sensor thread for video streaming **/
	void setResolution(int width, int height);
	int allocImageBuffer();
	void deallocImageBuffer();
	void writeImageBuffer(cv::Mat);
	string GetStdoutFromCommand(string cmd);

	/** API's for video streaming thread**/
	std::pair<int, int> getResolution();

	static void AddSensorBufferID(string SensorID);
	//static int GetSensorIndex(string SensorID);
	static int GetBuffersNum();
	static int buffersNum;

	cv::Mat readImageBuffer();

	void NotifyOnClose();

};
