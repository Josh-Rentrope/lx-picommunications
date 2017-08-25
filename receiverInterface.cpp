/**
 * OpenCV video streaming over TCP/IP
 * Client: Receives video from server and display it
 * by Steve Tuenkam
 */

#include "opencv2/opencv.hpp"
#include "darknet.h"
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <thread>
#include <string>
using namespace cv;


void getConnection(char *serverIP, int serverPort)
{
  std::cout << "Starting getConnection("<< serverIP<< ", "<<serverPort<<")" << std::endl;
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
        }

        cv::imshow("CV Video Client", img);

        if (key = cv::waitKey(1) >= 0) break;
    }

    close(sokt);
}
void somethingElse(){
	//std::cout <<"Hey you" << std::endl;
}

network net;
layer l;
image **alphabet;
float nms;
float **probs;
box *boxes;
char *voc_names[] = {"aeroplane", "bicycle", "bird", "boat", "bottle", "bus", "car", "cat", "chair", "cow", "diningtable", "dog", "horse", "motorbike", "person", "pottedplant", "sheep", "sofa", "train", "tvmonitor"};

void setup_yolo(char *cfgfile, char *weightfile)
{
    std::cout << "loading alphabet.." << std::endl;
    alphabet = load_alphabet();
    std::cout << "alphabet: loaded" << std::endl;
    net = parse_network_cfg(cfgfile);
    if(weightfile){
        load_weights(&net, weightfile);
    }
    l = net.layers[net.n-1];
    set_batch_network(&net, 1);
    srand(2222222);
    int j;
    nms=.4;
    boxes = (box*)calloc(l.side*l.side*l.n, sizeof(box));
    probs = (float**)calloc(l.side*l.side*l.n, sizeof(float *));
    for(j = 0; j < l.side*l.side*l.n; ++j) probs[j] = (float*)calloc(l.classes, sizeof(float *));
}
void execute_yolo(char *input){
    float thresh = 0.5;
    image im = load_image_color(input,0,0);
    image sized = resize_image(im, net.w, net.h);
    float *X = sized.data;
    network_predict(net, X);
    get_detection_boxes(l, 1, 1, thresh, probs, boxes, 0);
    if (nms) do_nms_sort(boxes, probs, l.side*l.side*l.n, l.classes, nms);
    draw_detections(im, l.side*l.side*l.n, thresh, boxes, probs, 0, voc_names, alphabet, 20);
    save_image(im, "predictions");
    show_image(im, "predictions");

    free_image(im);
    free_image(sized);
#ifdef OPENCV
    cvWaitKey(0);
    cvDestroyAllWindows();
#endif
}

int main(int argc, char** argv)
{

    // Setup the network
    std::cout << "Started yolo setup..." << std::endl;
    setup_yolo("cfg/yolov1/yolo-small.cfg", "weights/yolo-small.weights");
    std::cout << "yolo setup completed" << std::endl;

    if (argc < 3) {
           std::cerr << "Usage: cv_video_cli <serverIP> <serverPort> " << std::endl;
    }

	//--------------------------------------------------------
    //networking stuff: socket , connect
    //--------------------------------------------------------

    char*       serverIP;
    int         serverPort;
	/*
	serverIP = argv[1];
	serverPort = atoi(argv[2]);
	/**/
	FILE *lsofFile_p = popen(" curl -X GET 'http://logentix.com/getPis'", "r");

	if (!lsofFile_p)
	{
	return -1;
	}

	char buffer[10240];
	serverIP = fgets(buffer, sizeof(buffer), lsofFile_p);
	//serverIP =;
	std::cout << serverIP << std::endl;
	serverPort = 4097;
    std::thread pi_1(getConnection, serverIP, serverPort);
  	pi_1.detach();
    std::thread pi_2(somethingElse);
  	pi_2.detach();
	std::cout << "Threaded and Breaded" << std::endl;
	while(1){
		continue;
	}


    return 0;
}
