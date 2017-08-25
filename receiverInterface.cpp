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

void opencv_to_stb(Mat src, image dst){
  int rows, cols, chans;
  rows  = src.rows;
  cols  = src.cols;
  chans = 3;

  dst.w = cols;
  dst.h = rows;
  dst.c = chans;
  dst.data = new float[rows*cols*chans];

  float *float_ref = (float*)src.data;
  for(int r=0; r<rows; ++r){
    for(int c=0; c<cols; ++c){
      for(int ch=0; ch<chans; ++ch){
        dst.data[ch*cols*rows + c*rows + r] = float_ref[r*cols*chans + c*chans + ch];
      }
    }
  }
}

void stb_to_opencv(image src, Mat dst){
  int rows, cols, chans;
  rows  = src.h;
  cols  = src.w;
  chans = src.c;
  std::cout << "src chans: " << chans << std::endl;
  std::cout << "src size: " << rows*cols*chans << std::endl;
  dst.create(rows, cols, CV_32FC3);
  float *float_data = (float*)dst.data;
  for(int r=0; r<rows; ++r){
    for(int c=0; c<cols; ++c){
      for(int ch=0; ch<chans; ++ch){
        std::cout << "dst ind: " << r*cols*chans + c*chans + ch << std::endl;
        std::cout << "src ind: " << ch*cols*rows + c*rows + r << std::endl;
        float_data[r*cols*chans + c*chans + ch] = src.data[ch*cols*rows + c*rows + r];
      }
    }
  }
}


network net;
layer l;
image **alphabet;
float nms;
float **probs;
box *boxes;
char *voc_names[] = {"aeroplane", "bicycle", "bird", "boat", "bottle", "bus", "car", "cat", "chair", "cow", "diningtable", "dog", "horse", "motorbike", "person", "pottedplant", "sheep", "sofa", "train", "tvmonitor"};
Mat final_img;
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
void execute_yolo(Mat img){
    float thresh = 0.25;
    Mat sized_img;
    std::cout << "Resizing img" << std::endl;
    resize(img, sized_img, Size(net.w, net.h));
    std::cout << "Resize successful" << std::endl;
    Mat final_img;
    sized_img.convertTo(final_img, CV_32FC3, 1/255.0);
    imshow("Converted to float", final_img); // This should have had its data modified by the last statement
    cvWaitKey(0);

    std::cout << "Converting from opencv to stb" << std::endl;
    image im1;
    opencv_to_stb(final_img, im1);
    std::cout << "Result dimentions: (" << im1.w << ", "<<im1.h << ", " << im1.c << ")" << std::endl;

    std::cout << "Converting from stb to opencv" << std::endl;
    Mat other;
    stb_to_opencv(im1, other);
    std::cout << "Conversion complete" << std::endl;
    imshow("Converted to STB and back", other);
    cvWaitKey(0);

    //image im = load_image_color(input,0,0);
    //image sized = resize_image(im, net.w, net.h);
    std::cout << "Feeding img to network" << std::endl;
    float *X = (float*)(final_img.data);
    network_predict(net, X);
    get_detection_boxes(l, 1, 1, thresh, probs, boxes, 0);
    if (nms) do_nms_sort(boxes, probs, l.side*l.side*l.n, l.classes, nms);
    image im;

    imshow("After pass to network", final_img); // This should have had its data modified by the last statement
    cvWaitKey(0);
    draw_detections(im, l.side*l.side*l.n, thresh, boxes, probs, 0, voc_names, alphabet, 20);
    final_img.data = (uchar*)im.data;
    imshow("After draw detections", final_img); // This should have had its data modified by the last statement
    cvWaitKey(0);
    cvDestroyAllWindows();
    //save_image(im, "predictions");
    //show_image(im, "predictions");

    //free_image(im);
    //free_image(sized);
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

    // Stand-in stream
    // VideoCapture cap(0);
    // Mat frame;
    // cap >> frame;
    Mat frame = imread("data/dog.jpg");
    imshow("Sanity check",frame);
    cvWaitKey(0);
    cvDestroyAllWindows();
    execute_yolo(frame);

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
    //std::thread pi_1(getConnection, serverIP, serverPort);
  	//pi_1.detach();
    //std::thread pi_2(somethingElse);
  	//pi_2.detach();
	std::cout << "Threaded and Breaded" << std::endl;
	while(1){
		continue;
	}


    return 0;
}
