#include "vicarios_streaming_server/Param.h"

Settings::Settings(string _ip)
{
    ip = _ip;
}

void Settings::SetFromVideoStreamRequest(VideoStreamRequest _request, bool bVerbose)
{
	stream = VIDEO_STREAM;
	bolON = true;
	id = _request.id;
	framerate = _request.framerate;

    if(bVerbose)
    {
       std::cout << "ID: " << id.c_str() << std::endl;
       std::cout <<"Framerate: "<< framerate << std::endl;
    }

	SetBitRate(_request.bitrate, bVerbose);
	SetQuality(_request.quality, bVerbose);
	SetStereoSettings(_request.stereo_setting, bVerbose);

    //pc_type = 2; //Now set it to 2; As it is the default type;
	//Although clients send request for video only; If the senor is close or to be re-open.
	//Then, we always open it video plus pcl mode. Hence, we need all the parameters.
	//Thus, if the parameters aren't available; We'll juts assign it to the default values;
	//This assumption is only for the video and pcl callback. Not for the combined callback;
	//Since combined has all the parameters for the sensors.
    SetPointCloudSettings(2, 5.5, bVerbose);

    return;
}

void Settings::SetFromAudioStreamRequest(AudioStreamRequest _request, bool bVerbose)
{
	stream = AUDIO_STREAM;
	bolON = true;
	id = _request.id;

    if(bVerbose)
    {
       std::cout << "SetFromAudioStreamRequest ID: " << id.c_str() << std::endl;
    }

    return;
}

void Settings::SetFromPCStreamRequest(PointCloudStreamRequest _request, bool bVerbose)
{
    stream = PCL_STREAM;
    bolON = true;
    id = _request.id;
    framerate = _request.framerate;

    if(bVerbose)
    {
        std::cout << "ID: " << id.c_str() << std::endl;
        std::cout <<"Framerate: "<< framerate << std::endl;
    }

    SetPointCloudSettings(_request.pc_type, _request.max_depth, bVerbose);
    SetBitRate(_request.bitrate, bVerbose);
	SetQuality(_request.quality, bVerbose);

    // There is no stereo_setting for PC; So we assign it has default
    view = 1;
    imageType = "monocular";
}

void Settings::SetFromCombinedStreamRequest(VideoPointCloudCombinedRequest _request, bool bVerbose)
{
    stream = COMBINED_STREAM;
    bolON = true;
    id = _request.id;
    framerate = _request.framerate;

    if(bVerbose)
    {
        std::cout << "ID: " << id.c_str() << std::endl;
        std::cout <<"Framerate: "<< framerate << std::endl;
    }

    SetPointCloudSettings(_request.pc_type, _request.max_depth, bVerbose);
    SetBitRate(_request.bitrate, bVerbose);
	  SetQuality(_request.quality, bVerbose);
    SetStereoSettings(_request.stereo_setting, bVerbose);

    return;
}

void Settings::SetBitRate(int _bitRate, bool bVerbose)
{
    switch(_bitRate)
    {
        case VideoStreamRequest::LOW:
            bitrate="16000000";
            break;
        case VideoStreamRequest::MEDIUM:
            bitrate="16000000";
            break;
        case VideoStreamRequest::HIGH:
            bitrate="16000000";
            break;
        case VideoStreamRequest::CUSTOM:
            bitrate="16000000";
            break;
        default:
            bitrate="16000000";
            if(bVerbose)
                std::cout<<"Bitrate: Unsupported!" << std::endl;
            return;
            break;
    }

    if(bVerbose)
        std::cout<<"Bitrate: " << bitrate.c_str() << std::endl;
}

void Settings::SetQuality(int _quality, bool bVerbose)
{
    switch(_quality)
    {
		case VideoStreamRequest::LOW:
			quality = VideoStreamRequest::LOW;
            if(bVerbose)
                std::cout<<"Quality: LOW" << std::endl;
			break;

		case VideoStreamRequest::MEDIUM:
			quality = VideoStreamRequest::MEDIUM;
            if(bVerbose)
                std::cout<<"Quality: MEDIUM" << std::endl;
			break;

		case VideoStreamRequest::HIGH:
			quality = VideoStreamRequest::HIGH;
            if(bVerbose)
                std::cout<<"Quality: HIGH" << std::endl;
			break;

		case VideoStreamRequest::CUSTOM:
			//Need to define using height and width.
			quality = VideoStreamRequest::HIGH;
            if(bVerbose)
                std::cout<<"Quality: CUSTOM" << std::endl;
			break;

		default :
			quality = VideoStreamRequest::LOW;
            if(bVerbose)
                std::cout<<"Unsupported quality setting required." << std::endl;
			break;
	}
}

void Settings::SetStereoSettings(int _stereoSettings, bool bVerbose)
{
    switch(_stereoSettings)
    {
		case VideoStreamRequest::MONO_L:
			view = 1;
			imageType = "monocular";
            if(bVerbose)
                std::cout<<"View: MONO_L" << std::endl;
			break;

		case VideoStreamRequest::MONO_R:
			view = 2;
			imageType = "monocular";
            if(bVerbose)
                std::cout<<"View: MONO_R" << std::endl;
			break;

		case VideoStreamRequest::STEREO_SBS:
			view = 3;
			imageType = "stereo";
            if(bVerbose)
                std::cout<<"View: STEREO_SBS" << std::endl;
			break;

		default :
			view = 1;
			imageType = "monocular";
            if(bVerbose)
            {
                std::cout<<"View : Unsupported!" << std::endl;
                std::cout<<"Forcing View to: MONO_L" << std::endl;
            }
			break;
	}
}


void Settings::SetPointCloudType(int _pcType, bool bVerbose)
{
    switch(_pcType)
    {
		case PointCloudStreamRequest::XYZ:
			pc_type = 1;
            if(bVerbose)
                std::cout<<"PCL TYPE: XYZ" << std::endl;

			break;

		case PointCloudStreamRequest::XYZRGB:
			pc_type = 2;
            if(bVerbose)
                std::cout<<"PCL TYPE: XYZ & RGB" << std::endl;

			break;

		default :
            if(bVerbose)
                std::cout<<"PCL setting: UNAVAILABLE!" << std::endl;
			break;
	}
}


void Settings::SetDepthRange(float _depthRange, bool bVerbose)
{
    depthRange = _depthRange;

    if(bVerbose)
        std::cout<<"Depth Range: " << depthRange << std::endl;
}

void Settings::SetPointCloudSettings(int _pcType, float _depthRange, bool bVerbose)
{
    SetPointCloudType(_pcType, bVerbose);
    SetDepthRange(_depthRange, bVerbose);
}


void Settings::SetIOs(SensorInfo _info)
{
    serial = _info.serial_str;
    videoPort = _info.videoPort;
    pclPort = _info.pclPort;
    audioPort = _info.audioPort;
    usbCameraPath = _info.usbCameraPath;
    isItZed = _info.isItZed;
    isItRS = _info.isItRS;
    isUSBCam = _info.isUSBCam;
    isThermalCam = _info.isThermalCam;
}

// checks if the two provided settings have the same value for most important fields
bool Settings::AreTheSame(Settings _a, Settings _b)
{
    return (_a.pc_type == _b.pc_type        &&
            _a.id == _b.id                  &&
            _a.framerate == _b.framerate    &&
            _a.bitrate == _b.bitrate        &&
            _a.quality == _b.quality        &&
            _a.view == _b.view              &&
            _a.imageType == _b.imageType    &&
            _a.depthRange == _b.depthRange);
}
