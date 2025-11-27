#pragma once

//#include <boost/asio.hpp>

///////these should be the only includes we need from boost/asio.hpp /////////////////
#include <boost/asio/io_service.hpp>
#include <boost/asio/ip/tcp.hpp>
#include <boost/asio/streambuf.hpp>
#include <boost/asio/placeholders.hpp>
#include <boost/asio/read.hpp>
#include <boost/asio/write.hpp>
#include <boost/thread/pthread/condition_variable_fwd.hpp>
#include <boost/make_shared.hpp>
///////////////////////////////////////



#include <boost/enable_shared_from_this.hpp>

#include <pcl/point_cloud.h>
#include <pcl/point_types.h>

#include <pcl/common/generate.h>
#include <pcl/common/random.h>

#include <pcl/compression/octree_pointcloud_compression.h>
#include <pcl/cloud_codec_v2/point_cloud_codec_v2.h>

#include <iostream>
#include <thread>
#include <chrono>
#include <functional>



class Streamer;


///////////////////////// SERVER /////////////////////////

class PCAsyncServer : public boost::enable_shared_from_this<PCAsyncServer>
{

private:
	boost::asio::io_service IOService;
	boost::asio::ip::tcp::acceptor Acceptor;
	boost::asio::ip::tcp::socket Sock;

	pcl::common::CloudGenerator<pcl::PointXYZRGB, pcl::common::UniformGenerator<float>> PCGenerator;
	pcl::PointCloud<pcl::PointXYZRGB>::Ptr CloudOut;

	pcl::io::OctreePointCloudCodecV2<pcl::PointXYZRGB>::Ptr PointCloudEncoder_V2;

  	Streamer* PCStreamer = nullptr;

public:


  typedef boost::shared_ptr<PCAsyncServer> PCServerPointer;



	std::ostream WriteStream;
	boost::asio::streambuf WriteStreamBuf;

	const float BoxSize = 1.0;


	// Constructor
	PCAsyncServer(int _Port);



  // creating the pointer
  static PCServerPointer Create(int _Port)
  {
    return boost::make_shared<PCAsyncServer>(_Port);
  }




  void SetPCStreamer(Streamer* InStreamer);

	~PCAsyncServer();

	// Run the server
	void Run();

	void StopServer();

	static void PrintBoostError(const boost::system::error_code& Error)
	{
    std::cout<<"Boost Error: "<<Error.message().c_str()<<std::endl;
	}

private:


	void InitVariables();
	void GrabPointCloud();

	// Start accepting connections
	void StartAccept();

	void WaitForClientRequest();
	void ServePayloadSize();
	void ServePointCloud();

	// handlers

	void HandleAccept(const boost::system::error_code& Err);

	void HandleClientRequest(const boost::system::error_code& Err, size_t BytesTransferred);
	void HandleServedPayloadSize(const boost::system::error_code& Err, size_t BytesTransferred);
	void HandleServedPointCloud(const boost::system::error_code& Err, size_t BytesTransferred);

	int LastBufferSize;

	size_t PayloadSize;
	char Return;

	void UpdateBufferSize(int BufSize);

	boost::condition_variable EncodingDone;
	boost::mutex EncodingMutex;
	bool bIsEncoding = false;

	bool bStopped = false;
};


class PCAsyncServerRunner
{
public:

  PCAsyncServerRunner(int InServerPort, Streamer* InPCStreamer);
  ~PCAsyncServerRunner();

  bool Shutdown();

  int ServerPort;
  Streamer* PCStreamer = nullptr;

private:

  std::thread* Thread = nullptr;

  void Run();
  bool StopThreadInternal();

  PCAsyncServer::PCServerPointer TheServer = nullptr;
};
