#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h> 
#include <opencv2/core/core.hpp>
#include <opencv2/highgui/highgui.hpp>
#include <opencv2/imgproc/imgproc.hpp>
#include <raspicam/raspicam_cv.h>
#include <iostream>
#include <chrono>

using namespace cv;
using namespace std;

void error(const char *msg)
{
    perror(msg);
    exit(0);
}

int main(int argc, char *argv[])
{
    int sockfd, portno, n;
    struct sockaddr_in serv_addr;
    struct hostent *server;

    char buffer[256];
    if (argc < 3) {
       fprintf(stderr,"usage %s hostname port\n", argv[0]);
       exit(0);
    }
    portno = atoi(argv[2]);
    sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) 
        error("ERROR opening socket");
    server = gethostbyname(argv[1]);
    if (server == NULL) {
        fprintf(stderr,"ERROR, no such host\n");
        exit(0);
    }
    bzero((char *) &serv_addr, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET;
    bcopy((char *)server->h_addr, 
         (char *)&serv_addr.sin_addr.s_addr,
         server->h_length);
    serv_addr.sin_port = htons(portno);
    if (connect(sockfd,(struct sockaddr *) &serv_addr,sizeof(serv_addr)) < 0) 
        error("ERROR connecting");

    namedWindow( "Client", CV_WINDOW_AUTOSIZE );// Create a window for display.

    raspicam::RaspiCam_Cv Camera; //Cmaera object
    //Open camera 
    Camera.set( CV_CAP_PROP_FORMAT, CV_8UC1 );
    cout<<"Opening Camera..."<<endl;
 if (!Camera.open()) 
    {
        cout << "no cam" << endl;
    }

    Camera.set(CV_CAP_PROP_GAIN, 50); // values range from 0 to 100
    Camera.set(CV_CAP_PROP_EXPOSURE, 55); //-1 is auto, values range from 0 to 100
    

	/*Mat image;
        image = imread(argv[3], CV_LOAD_IMAGE_COLOR);
        if(! image.data )                              // Check for invalid input
        {
            cout <<  "Could not open or find the image" << std::endl ;
            return -1;
        }/**/
Mat image;
    while( waitKey(33) != 27){
        
        Camera.grab();
        Camera.retrieve ( image);
   	imshow( "Client", image );
	resize(image, image, cv::Size(600,600));
	typedef std::chrono::high_resolution_clock Clock;
	typedef std::chrono::milliseconds milliseconds;
	Clock::time_point t0 = Clock::now();
        n = write(sockfd,image.data,image.total()*image.channels());
        imwrite("thisimage.png",image);
	Clock::time_point t1 = Clock::now();
	milliseconds ms = std::chrono::duration_cast<milliseconds>(t1 - t0);
	std::cout << ms.count() << "ms\n";

        if (n < 0) 
             error("ERROR writing to socket");
//cout << "one time" << endl;
  	
    }
    close(sockfd);
    waitKey(0);
    return 0;
}