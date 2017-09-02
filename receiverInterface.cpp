/**
 * OpenCV video streaming over TCP/IP
 * Client: Receives video from server and display it
 * by Steve Tuenkam
 */

#include "opencv2/opencv.hpp"
#include <sys/socket.h> 
#include <arpa/inet.h>
#include <unistd.h>
#include <thread>  
#include <string>
#include <vector>
#include <X11/Xlib.h>
using namespace cv;

class CameraObject{
	public:
		CameraObject();
		~CameraObject();
		cv::Mat mainMat;
};
CameraObject::CameraObject(){};
CameraObject::~CameraObject(){};
 
void getConnection(char *serverIP, int serverPort,CameraObject *camObj)
{
	 int         sokt;
    //char*       serverIP;
    //int         serverPort;

    struct  sockaddr_in serverAddr;
    socklen_t           addrLen = sizeof(struct sockaddr_in);
    if ((sokt = socket(PF_INET, SOCK_STREAM, 0)) < 0) {
        std::cerr << "socket() failed" << std::endl;
    }
    serverAddr.sin_family = PF_INET;
    serverAddr.sin_addr.s_addr = inet_addr(serverIP);
    serverAddr.sin_port = htons(serverPort);

    if (connect(sokt, (sockaddr*)&serverAddr, addrLen) < 0) {
        std::cerr << "connect() failed!" << std::endl;
    }
	 //----------------------------------------------------------
    //OpenCV Code
    //----------------------------------------------------------

    cv::Mat img;
	
    img = cv::Mat::zeros(480 , 640, CV_8UC1);    
    int imgSize = img.total() * img.elemSize();
	
    uchar *iptr = img.data;
	
    int bytes = 0;
    int key;
    //make img continuos
    if ( ! img.isContinuous() ) { 
          img = img.clone();
    }
        
    std::cout << "Image Size:" << imgSize << std::endl;


    cv::namedWindow("CV Video Client",1);

    while (key != 'q') {

        if ((bytes = recv(sokt, iptr, imgSize , MSG_WAITALL)) == -1) {
            std::cerr << "recv failed, received bytes = " << bytes << std::endl;
			usleep(1000000);
        }
        
        //cv::imshow("CV Video Client", img); 
		camObj->mainMat = img;
      
        if (key = cv::waitKey(1) >= 0) break;
    }   
	
    close(sokt);
}
void somethingElse(){
	//std::cout <<"Hey you" << std::endl;
}




int main(int argc, char** argv)
{

    if (argc < 3) {
           std::cerr << "Usage: cv_video_cli <serverIP> <serverPort> " << std::endl;
    }
	
	//--------------------------------------------------------
    //networking stuff: socket , connect
    //--------------------------------------------------------
   
    char*       serverIP1;
    char*       serverIP2;
    int         serverPort;

	FILE *lsofFile_p = popen(" curl -X GET 'http://logentix.com/getPis'", "r");
	
	if (!lsofFile_p)
	{
		return -1;
	}
	//XInitThreads();
	char buffer[10240];
	char buffer2[10240];
	serverIP1 = fgets(buffer, sizeof(buffer), lsofFile_p);
	serverIP2 = fgets(buffer2, sizeof(buffer2), lsofFile_p);
	std::cout << serverIP1 << std::endl;
	std::cout << serverIP2 << std::endl;
	serverPort = 4097;
	//CameraObject camObj;
	CameraObject *camObj = new CameraObject;
	std::thread pi_1(getConnection, serverIP1, serverPort, camObj);
	pi_1.detach();
	//std::thread pi_2(getConnection, serverIP2, serverPort);
	//pi_2.detach();/**/
	std::cout << "Threaded Init" << std::endl;
	while(1){
		//continue;
		
		usleep(30000);
		if(!camObj->mainMat.empty()){
        	cv::imshow("CamObject Loop", camObj->mainMat); 
		}
		//std::cout << "Hello" << std::endl;
		/**/
	}
    return 0;
}	