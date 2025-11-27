#include <iostream>
#include <thread>
#include <chrono>

class ThreadWrapper
{
private:
    std::thread* fantastic_thread = nullptr;
    
    bool bRunning = false;
    bool bStopThread = false;
    int counter = 0;
    
public:
    
    // constructor creates thread - which will also start
    ThreadWrapper(std::string _Text)
    {
        counter = 0;
        fantastic_thread = new std::thread(&ThreadWrapper::Run, this, _Text);
    };
    
    // destructor will try to stop the thread, and then wait for it to finish with Join()
    ~ThreadWrapper()
    {
        Stop();
        //Join();
        
        if(fantastic_thread)
            delete fantastic_thread;
    }
    
    // some foo function to show that the thread is running
    void Run(std::string _Text)
    {
        bRunning = true;
        
        while(bRunning)
        {
            std::cout << _Text << ": " << counter <<std::endl;
            counter++;
            
            // was Stop() called?
            if(bStopThread)
                bRunning = false;
        }
    }
    
    // will tell the thread function to stop
    bool Stop()
    {
        if(bRunning)
        {
            bStopThread = true;
            return true;
        }
        else
            return false;
    }
    
    // join wrapper which also checks if the thread exists, and can be joined
    bool Detach()
    {
        if(!fantastic_thread)
        {
            std::cout << "fantastic_thread is not initialized" << std::endl;
            return false;
        }
        
        if(fantastic_thread->joinable())
        {
            fantastic_thread->detach();
            return true;
        }
        
        std::cout << "fantastic_thread is not joinable" << std::endl;
        return false;
    }
    
};

ThreadWrapper* zed_ptr;
ThreadWrapper* rs_ptr;

ThreadWrapper* start_zed() 
{
    // create
    ThreadWrapper* tr = new ThreadWrapper("Hello thread");
    tr->Detach();
    return tr;
    
}

void stop_zed() 
{
    // delete (we know this also stops the thread)
    if(zed_ptr)
    {
        delete zed_ptr;
        std::cout << "Thread deleted!" << std::endl;
    }
    else
        std::cout << "mmmm....no thread to delete here?" << std::endl;    
}

bool videoStreamEnabler() 
{
   std::cout << "Video Stream enabler: Gonna start Zed" << std::endl;
   zed_ptr = start_zed();
}

bool stopStream() 
{
   std::cout << "Stop Streamer: Gonna stop Zed" << std::endl;
   stop_zed();
}

int main(int argc, const char * argv[])
{
    

    std::cout << "\n Calling the Video Stream enabler \n" << std::endl;
    videoStreamEnabler();
    
    // wait a bit
    std::this_thread::sleep_for(std::chrono::milliseconds(10));
    
    std::cout << "\n Calling the Stop Streamer \n" << std::endl;  
    stopStream();
 
    return 0;
}
