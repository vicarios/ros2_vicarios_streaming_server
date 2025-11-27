#include "vicarios_streaming_server/Buffer.h"

#include <pcl/io/pcd_io.h>
#include <pcl/io/ply_io.h>

typedef pcl::PointCloud<pcl::PointXYZRGB> pclDataType;
typedef pcl::PointCloud<pcl::PointXYZRGB>::Ptr pclPtr;


Buffer::Buffer()
{

	bPointCloudBusy = false;
	//cout <<"------------Buffer constructor called-----------------" <<endl;
}

Buffer::~Buffer()
{
	//cout <<"------------Buffer destructor called-----------------" <<endl;
}

/** API's for sensor thread for video streaming **/
void Buffer::setResolution(int width, int height)
{
	cout<<"From Buffer.setResolution: "<<width<<" * "<<height<<endl;

	videoResolution.first = width;
	videoResolution.second = height;
}

int Buffer::allocImageBuffer()
{
	if(imageBuff)
		deallocImageBuffer();

	imageBuff = new cv::Mat;
	return 1;
}

void Buffer::deallocImageBuffer()
{
	delete (imageBuff);
	imageBuff = nullptr;
}

void Buffer::writeImageBuffer(cv::Mat imageFromSensor)
{
	//cout<<"gonna lock"<<endl;
	std::unique_lock<std::mutex> mWriterLock(_VideoMutex);
		//cout<<"gonna access buffer"<<endl;
		*(imageBuff) = imageFromSensor;
		//cout<<"access buffer done"<<endl;
	mWriterLock.unlock();
	//cout<<"unlock"<<endl;
	_VideoCond.notify_one();
	//cout<<"notify"<<endl;
}

void Buffer::NotifyOnClose()
{
	_VideoCond.notify_all();
	filteredPointCloudCond.notify_all();
}

string Buffer::GetStdoutFromCommand(string cmd)
{
	string data;
	FILE * stream;
	const int max_buffer = 256;
	char buffer[max_buffer];
	cmd.append(" 2>&1");
	stream = popen(cmd.c_str(), "r");

	if (stream)
	{
		while (!feof(stream))
		{
			if(fgets(buffer, max_buffer, stream) != NULL)
				data.append(buffer);
		}

		pclose(stream);
	}
	return data;
}



/** API's for video streaming thread**/
std::pair<int, int> Buffer::getResolution()
{
	return videoResolution;
}


cv::Mat Buffer::readImageBuffer()
{
	cv::Mat imageFromBuff;
	std::unique_lock<std::mutex> mReaderLock(_VideoMutex);
		_VideoCond.wait(mReaderLock);
		imageFromBuff = *(imageBuff);
	mReaderLock.unlock();

	return imageFromBuff;
}

/** API's for sensor thread for pcl streaming **/
bool Buffer::PointCloudBusy()
{
	//cout<<"point cloud is busy"<<endl;
	return bPointCloudBusy;
}

int Buffer::allocPclBuffer()
{
	pclPtr ptr {new pclDataType};
	pclBuff =  ptr; //Now pclBuff type can be pclDataType*(raw ptr) or pclPtr (shared ptr);
	return 1;
}

void Buffer::setBuffSize(size_t area1)
{
	pclBuff->points.resize(area1);
}

void Buffer::writeZedPclBuffer(sl::Mat* zedPcl, size_t area)
{
	//cout<<"writeZedPclBuffer: begin"<<endl;
	pclBuff->points.resize(area);
	float *p_data_cloud = zedPcl->getPtr<float>();
	int i = 0;

	//cout<<"writeZedPclBuffer: gonna lock"<<endl;
	std::unique_lock<std::mutex> mWriterLock(_PclMutex);
		filteredPointCloudCond.wait(mWriterLock, [&] {return !PointCloudBusy();});

		//cout<<"writeZedPclBuffer: done waiting"<<endl;
		for (auto &it : pclBuff->points)
		{
			float X = p_data_cloud[i];
			if (!isValidMeasure(X))
			{	// Checking if it's a valid point
				it.x = it.y = it.z = it.rgb = 0;
			}
			else
			{
				it.x = X;
				it.y = p_data_cloud[i+1];
				it.z = p_data_cloud[i+2];
				it.rgb = convertColor(p_data_cloud[i+3]); // Convert a 32bits float into a pcl .rgb format
			}
			i+= 4;
		}

	mWriterLock.unlock();
	//cout<<"writeZedPclBuffer: unlocked"<<endl;

	filteredPointCloudCond.notify_all();
}

std::tuple<int, int, int> Buffer::RGB_Texture(rs2::video_frame texture, rs2::texture_coordinate Texture_XY)
{
	// Get Width and Height coordinates of texture
	int width  = texture.get_width();  // Frame width in pixels
	int height = texture.get_height(); // Frame height in pixels

	// Normals to Texture Coordinates conversion
	int x_value = min(max(int(Texture_XY.u * width  + .5f), 0), width - 1);
	int y_value = min(max(int(Texture_XY.v * height + .5f), 0), height - 1);

	int bytes = x_value * texture.get_bytes_per_pixel();   // Get # of bytes per pixel
	int strides = y_value * texture.get_stride_in_bytes(); // Get line width in bytes
	int Text_Index =  (bytes + strides);
	const auto New_Texture = reinterpret_cast<const uint8_t*>(texture.get_data());

	// RGB components to save in tuple
	int NT1 = New_Texture[Text_Index];
	int NT2 = New_Texture[Text_Index + 1];
	int NT3 = New_Texture[Text_Index + 2];
	return std::tuple<int, int, int>(NT1, NT2, NT3);
}

void Buffer::writeRealSensePclBuffer(rs2::points* points, rs2::video_frame color)
{
	// Object Declaration (Point Cloud)
	pclPtr cloud {new pclDataType};

    // Declare Tuple for RGB value Storage (<t0>, <t1>, <t2>)
    std::tuple<uint8_t, uint8_t, uint8_t> RGB_Color;

    //================================
    // PCL Cloud Object Configuration
    //================================
    // Convert data captured from Realsense camera to Point Cloud
	auto sp = points->get_profile().as<rs2::video_stream_profile>();
	cloud->width  = static_cast<uint32_t>(sp.width());
	cloud->height = static_cast<uint32_t>(sp.height());
	cloud->is_dense = false;
	cloud->points.resize(points->size());
	pclBuff->points.resize(points->size());

    auto Texture_Coord = points->get_texture_coordinates();
    auto Vertex = points->get_vertices();

    // Iterating through all points and setting XYZ coordinates
    // and RGB values
    for (int i = 0; i < points->size(); i++)
	{
		cloud->points[i].x = Vertex[i].x;
		cloud->points[i].y = Vertex[i].y;
		cloud->points[i].z = Vertex[i].z;

		// Get Width and Height coordinates of texture
		int width  = color.get_width();  // Frame width in pixels
		int height = color.get_height(); // Frame height in pixels

		// Normals to Texture Coordinates conversion
		int x_value = min(max(int(Texture_Coord[i].u * width  + .5f), 0), width - 1);
		int y_value = min(max(int(Texture_Coord[i].v * height + .5f), 0), height - 1);

		int bytes = x_value * color.get_bytes_per_pixel();   // Get # of bytes per pixel
		int strides = y_value * color.get_stride_in_bytes(); // Get line width in bytes
		int Text_Index =  (bytes + strides);
		const auto New_Texture = reinterpret_cast<const uint8_t*>(color.get_data());

		// RGB components to save in tuple
		int NT1 = New_Texture[Text_Index];
		int NT2 = New_Texture[Text_Index + 1];
		int NT3 = New_Texture[Text_Index + 2];
		RGB_Color = std::tuple<int, int, int>(NT1, NT2, NT3);

		cloud->points[i].r = get<2>(RGB_Color);
		cloud->points[i].g = get<1>(RGB_Color);
		cloud->points[i].b = get<0>(RGB_Color);
    }

	std::unique_lock<std::mutex> mWriterLock(_PclMutex);
		filteredPointCloudCond.wait(mWriterLock, [&] {return !PointCloudBusy();} );
		copyPointCloud(*cloud, *pclBuff);
 	mWriterLock.unlock();
	filteredPointCloudCond.notify_all();
}

void Buffer::deallocPclBuffer()
{
	if(pclBuff)
	{
		pclBuff->clear();
		pclBuff = nullptr;
	}

}

pclPtr Buffer::getPclBufferPtr()
{
	return pclBuff;
}

void Buffer::readPclBuffer(pclPtr pclPtrFromStreamer)
{
	/*if(!pclBuff->empty())
	{*/
	// trying to wait for a point cloud also when empty

		std::unique_lock<mutex> mReaderLock(_PclMutex); // was locking on mu
			filteredPointCloudCond.wait(mReaderLock, [&]
				{
					return (!PointCloudBusy() && !pclBuff->empty()); // waiting for the point cloud not to be busy and not empty
				}
			);
			//cout<<"readZedPclBuffer: pcl buff in usage"<<endl;
			bPointCloudBusy = true;
			copyPointCloud(*pclBuff, *pclPtrFromStreamer);
			pclBuff->clear();
			bPointCloudBusy = false;
			//cout<<"readZedPclBuffer: pcl buff is free"<<endl;
		mReaderLock.unlock();
		filteredPointCloudCond.notify_all();

	/*}
	else
	{
		//cout<<"readPclBuffer: pcl from buffer is empty "<<endl;
	}*/

}

/** This function convert a RGBA color packed into a packed RGBA PCL compatible format **/
inline float Buffer::convertColor(float colorIn)
{
	//cout<<"convert color on"<<endl;
	uint32_t color_uint = *(uint32_t *) & colorIn;
	unsigned char *color_uchar = (unsigned char *) &color_uint;
	color_uint = ((uint32_t) color_uchar[0] << 16 | (uint32_t) color_uchar[1] << 8 | (uint32_t) color_uchar[2]);
	return *reinterpret_cast<float *> (&color_uint);
	//cout<<"convert color off"<<endl;
}


// todo: why are we using two separate buffer id lists for video and pcl?
void Buffer::AddSensorBufferID(string SensorID)
{
	/*Buffer::videoBufferIndex.insert(std::pair<string,int>(SensorID, GetBuffersNum()));
	Buffer::pclBufferIndex.insert(std::pair<string,int>(SensorID, GetBuffersNum()));

	Buffer::videoResolutionMap.insert(std::pair<string, std::pair<int, int>>(SensorID, std::make_pair(0,0)));

	Buffer::buffersNum++;*/
}

/*int Buffer::GetSensorIndex(string SensorID)
{
	map<string, int>::iterator itr;

	for (itr = videoBufferIndex.begin(); itr != videoBufferIndex.end(); ++itr)
	{
		if(itr->first == SensorID)
		{
			return itr->second;
		}
	}

	return -2;
}*/

int Buffer::GetBuffersNum()
{
	return Buffer::buffersNum;
}

int Buffer::buffersNum = 0;


// we might be able to get rid of these
/*std::map<string, int> Buffer::videoBufferIndex;
std::map<string, int> Buffer::pclBufferIndex;
std::map<std::string, std::pair<int, int>> Buffer::videoResolutionMap;*/
