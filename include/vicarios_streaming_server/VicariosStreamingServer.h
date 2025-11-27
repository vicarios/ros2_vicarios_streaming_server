
#include <iostream>
#include <string>
#include <thread>
#include <mutex>
#include <map>
#include <vector>

#include "vicarios_streaming_server/Param.h"
#include "vicarios_streaming_server/VicariosSensors.h"

/*class Streamer;
class Settings;
class Sensor;
*/


class Sensor;
class Streamer;
class Settings;

// singleton class!
class VicariosStreamingServer
{
    /**
     * The VicariosStreamingServer's constructor/destructor should always be private to
     * prevent direct construction/desctruction calls with the `new`/`delete`
     * operator.
     */
private:
    static VicariosStreamingServer * pinstance_;
    static std::mutex mutex_;

protected:
    VicariosStreamingServer(const std::string _client_ip = ""): client_ip(_client_ip)
    {
    }
    ~VicariosStreamingServer() {}



    // client ip, we only have one client for now
    std::string client_ip;

    // storing info about each sensor
    std::vector<SensorInfo> sensor_info_vector;

    // a map with references about the available sensors
    std::map<std::string, Sensor*> sensors_map;

    // a map with references sensors id using their usb path as key
    std::map<std::string, std::string> usb_path_sensors_map;


    std::map<string, Streamer*> PCStreamersMap;
    std::map<string, Streamer*> VideoStreamersMap;
    std::map<string, Streamer*> CombinedStreamersMap;

    bool bAudioStreamRunning = false;
    string audioPort;
    int audio_pid = -1;


public:
    /**
     * VicariosStreamingServers should not be cloneable.
     */
    VicariosStreamingServer(VicariosStreamingServer &other) = delete;
    /**
     * VicariosStreamingServers should not be assignable.
     */
    void operator=(const VicariosStreamingServer &) = delete;
    /**
     * This is the static method that controls the access to the VicariosStreamingServer
     * instance. On the first run, it creates a VicariosStreamingServer object and places it
     * into the static field. On subsequent runs, it returns the client existing
     * object stored in the static field.
     */

    static VicariosStreamingServer *GetInstance(const std::string& value = "");

    void UpdateAvailableSensors();

    void PrintSensorInfo();


    Sensor* GetSensorFromID(std::string sensor_id);


    bool DoesStreamExist(std::string sensor_id, VicariosSensors::StreamType stream_type);
    Streamer* GetStreamerFromID(std::string sensor_id, VicariosSensors::StreamType stream_type);

    void TryToResumeUSBVideoPlayback(string id);

    bool DoesSensorInfoExist(std::string sensor_id);
    bool FindSensorInfoFromID(std::string sensor_id, SensorInfo& out_sensor_info);
    bool RemoveSensorInfoWithID(std::string sensor_id);
    void GetSensorInfoVector(std::vector<SensorInfo>& out_sensor_info_vec);

    // TODO: let's make these functions generic, by passing the type of stream as argument
    bool StartStream(Settings& settings, VicariosSensors::StreamType stream_type);
    bool StopStream(string id, VicariosSensors::StreamType stream_type, bool bypass_destruction = false);

    std::string GetClientIP() const
    {
        return client_ip;
    }

    void OnUSBCameraConnected(string camera_name, string camera_path, string vendor_id);
    void OnUSBCameraDisconnected(string camera_name, string camera_path, string vendor_id);


    // AUDIO is treated differently for the time being...
    bool StartAudioStream(std::string sensor_id);
    bool StopAudioStream(std::string sensor_id);

    std::string GetAudioPort() const
    {
        return audioPort;
    }

};
