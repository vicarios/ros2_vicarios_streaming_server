#include "ros/ros.h"

#include <iostream>
#include <string>
#include <thread>

#include "vicarios_messaging/srv/VideoStreamEnable.h"
#include "vicarios_messaging/srv/PointCloudStreamEnable.h"
#include "vicarios_messaging/srv/VideoPointCloudStreamEnable.h"

#include "vicarios_streaming_server/AvailableSensor.h"
#include "vicarios_streaming_server/Param.h"
#include "vicarios_streaming_server/Streamer.h"


using namespace vicarios_messaging;
