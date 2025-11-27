#include "vicarios_streaming_server/AsyncPCServer.h"

#include "vicarios_streaming_server/Streamer.h"
#include <boost/make_shared.hpp>
#define DEBUG_PRINTS 0

PCAsyncServer::PCAsyncServer(int _Port):
Acceptor(IOService, boost::asio::ip::tcp::endpoint(boost::asio::ip::tcp::v4(), _Port)),
Sock(IOService),
WriteStream(&WriteStreamBuf)
{
    InitVariables();
}


PCAsyncServer::~PCAsyncServer()
{
    StopServer();
}


// Accept section
void PCAsyncServer::StartAccept()
{
    if(bStopped)
        return;

    std::cout<<"[PCAsyncServer] 0 - Start Accept"<<std::endl;
    // start an async accept - this will be handled by the specified function.
    // In our case that is the HandleAccept function.
   /* Acceptor.async_accept(Sock,
                              boost::bind(&PCAsyncServer::HandleAccept, shared_from_this(),
                              boost::asio::placeholders::error));*/

    Acceptor.async_accept( Sock,
    [self = shared_from_this()](const boost::system::error_code &ec) {
        self->HandleAccept(ec);
    });

}

void PCAsyncServer::HandleAccept(const boost::system::error_code& Err)
{
    if(!Err)
    {
        // connected!
        std::cout<<"[PCAsyncServer] 0 - Connection successful!"<<std::endl;
        WaitForClientRequest();
    }
    else
    {
        std::cout<<"[PCAsyncServer]: something went wrong during connection!"<<std::endl;
        PrintBoostError(Err);
        StartAccept();
    }
}

// end of Accept section


void PCAsyncServer::WaitForClientRequest()
{
    if(bStopped)
        return;

    if(DEBUG_PRINTS)
        std::cout<<"[PCAsyncServer] 1 - Waiting for client request..."<<std::endl;

    // wait to receive a point cloud request from a client

    boost::asio::async_read( Sock, boost::asio::buffer(&Return, sizeof(Return)),
                                    [self = shared_from_this()](const boost::system::error_code& ec, std::size_t bytes_transferred)
                                    {
                                        self->HandleClientRequest(ec, bytes_transferred);
                                    });
    }

void PCAsyncServer::HandleClientRequest(const boost::system::error_code& Err, size_t BytesTransferred)
{
    if(!Err)
    {
        if(DEBUG_PRINTS)
            std::cout<<"[PCAsyncServer] 2 - client request was "<<Return<<std::endl;

        GrabPointCloud();
        ServePayloadSize();
    }
    else
    {
        PrintBoostError(Err);
    }
}


// this function needs to access an actual point cloud
void PCAsyncServer::GrabPointCloud()
{
    CloudOut->clear();

    // randomly generating a point cloud (or grabbing one from sensor!)
    // todo: fill CloudOut with an actual point cloud!
    //PCGenerator.fill(10, 1, *CloudOut);

    if(PCStreamer)
    {
        CloudOut = PCStreamer->GrabPointCloud();
    }


    WriteStreamBuf.consume(WriteStreamBuf.size());
    WriteStream.clear();

    if(PointCloudEncoder_V2 && CloudOut->points.size() > 0)
      PointCloudEncoder_V2->encodePointCloud(CloudOut, WriteStream);

    // 67 ms should more or less be 15Hz, making it 70
    // this sleep is here for testing purposes
    //std::this_thread::sleep_for(std::chrono::milliseconds(70));
}


void PCAsyncServer::ServePayloadSize()
{
    if(bStopped)
        return;

    PayloadSize = WriteStreamBuf.size();

    if(DEBUG_PRINTS)
        std::cout<<"[PCAsyncServer] 4 - Sending payload size:  "<<PayloadSize<<std::endl;

boost::asio::async_write( Sock, boost::asio::buffer(&PayloadSize, sizeof(PayloadSize)),
                                [self = shared_from_this()](const boost::system::error_code &ec, std::size_t bytes_transferred)
                                {
                                    self->HandleServedPayloadSize(ec, bytes_transferred);
                                });
}

void PCAsyncServer::HandleServedPayloadSize(const boost::system::error_code& Err, size_t BytesTransferred)
{
    if(!Err)
    {
        ServePointCloud();
    }
    else
    {
        PrintBoostError(Err);
    }
}



void PCAsyncServer::ServePointCloud()
{
    if(bStopped || PayloadSize == 0)
    {
        if(DEBUG_PRINTS)
            std::cout<<"[PCAsyncServer] 5 - Skipping sending point cloud, PayloadSize was 0!"<<std::endl;
        WaitForClientRequest();
        return;
    }

    if(DEBUG_PRINTS)
        std::cout<<"[PCAsyncServer] 5 - Sending point cloud now... "<<WriteStreamBuf.size()<<" bytes for "<<CloudOut->points.size()<<" points"<<std::endl;

    WriteStreamBuf.prepare(WriteStreamBuf.size());
    WriteStreamBuf.commit(WriteStreamBuf.size());

    boost::asio::async_write(Sock, WriteStreamBuf, boost::asio::transfer_exactly(PayloadSize),
                                    [self = shared_from_this()](const boost::system::error_code &ec, std::size_t bytes_transferred)
                                    {
                                        self->HandleServedPointCloud(ec, bytes_transferred);
                                    });

}

void PCAsyncServer::HandleServedPointCloud(const boost::system::error_code& Err, size_t BytesTransferred)
{
    if(!Err)
    {
        if(DEBUG_PRINTS)
            std::cout<<"[PCAsyncServer] 6 - Point cloud SENT!"<<std::endl;

        // starts again...
        WaitForClientRequest();
    }
    else
    {
        PrintBoostError(Err);
    }

}

void PCAsyncServer::UpdateBufferSize(int BufSize)
{
    LastBufferSize = BufSize;
    //std::cout<<"Buffer size updated: "<<LastBufferSize<<std::endl;
}

void PCAsyncServer::Run()
{
    // creates a local instance of socket's type move constructing it from socket.
    // Before the next line, the unnamed local instance is destructed, leaving socket in a "freshly constructed from io_service" state.
    // See: https://www.boost.org/doc/libs/1_63_0/doc/html/boost_asio/reference.html#boost_asio.reference.basic_stream_socket.basic_stream_socket.overload5
    // THANK YOU INTERNET, ONCE AGAIN
    decltype(Sock)(std::move(Sock));
    
    StartAccept();
    IOService.reset();
    IOService.run();
}

void PCAsyncServer::StopServer()
{
    if (!bStopped)
    {
        bStopped = true;

        if(Sock.is_open())
        {
            boost::system::error_code Err;
            Sock.shutdown(boost::asio::ip::tcp::socket::shutdown_both, Err);

            if(Err)
                PrintBoostError(Err);

            Sock.close();
        }

        IOService.stop();

        while (!IOService.stopped())
            ;

        std::cout<<"[PCAsyncServer] Server Stopped!"<<std::endl;
    }
}

void PCAsyncServer::InitVariables()
{
    uint32_t Seed = static_cast<uint32_t> (time(nullptr));

    const pcl::common::UniformGenerator<float>::Parameters XParams(-BoxSize, BoxSize, Seed++);
    PCGenerator.setParametersForX(XParams);
    const pcl::common::UniformGenerator<float>::Parameters YParams(-BoxSize, BoxSize, Seed++);
    PCGenerator.setParametersForY(YParams);
    const pcl::common::UniformGenerator<float>::Parameters ZParams(-BoxSize, BoxSize, Seed++);
    PCGenerator.setParametersForZ(ZParams);

    //CloudOut = boost::make_shared<pcl::PointCloud<pcl::PointXYZRGB>>();
    CloudOut = pcl::make_shared<pcl::PointCloud<pcl::PointXYZRGB>>();

    PointCloudEncoder_V2 = boost::make_shared<pcl::io::OctreePointCloudCodecV2<pcl::PointXYZRGB>>();
}

void PCAsyncServer::SetPCStreamer(Streamer* InStreamer)
{
      PCStreamer = InStreamer;
}





PCAsyncServerRunner::PCAsyncServerRunner(int InServerPort, Streamer* InPCStreamer)
{
    ServerPort = InServerPort;
    PCStreamer = InPCStreamer;

    Thread = new std::thread(&PCAsyncServerRunner::Run, this);
}

PCAsyncServerRunner::~PCAsyncServerRunner()
{
   Shutdown();

   if(Thread)
   {
        delete Thread;
        Thread = nullptr;
   }
}

void PCAsyncServerRunner::Run()
{
    // creates the server
    TheServer = PCAsyncServer::Create(ServerPort);

    // runs the server
    if(TheServer)
    {
        TheServer->SetPCStreamer(PCStreamer);
        TheServer->Run();
    }
    else
    {
      std::cout<<"[PCAsyncServerRunner] TheServer: not valid"<<std::endl;
    }
}

bool PCAsyncServerRunner::Shutdown()
{
    std::cout<<"[PCAsyncServerRunner] Shutdown called."<<std::endl;
    // stops the thread
    if(StopThreadInternal())
    {
        if (Thread)
        {
            if(Thread->joinable())
            {
                Thread->detach();
                return true;
            }
        }
    }

    return false;
}

bool PCAsyncServerRunner::StopThreadInternal()
{
    if(TheServer)
    {
        TheServer->StopServer();
        return true;
    }

    return false;
}
