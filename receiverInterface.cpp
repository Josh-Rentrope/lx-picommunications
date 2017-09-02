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
#include <vector>
#include <X11/Xlib.h>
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

void opencv_to_stb(Mat src, image &dst){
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
        dst.data[ch*rows*cols + r*cols + c] = float_ref[r*cols*chans + c*chans + ch];
      }
    }
  }
}

void stb_to_opencv(image src, Mat &dst){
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
        float_data[r*cols*chans + c*chans + ch] = src.data[ch*rows*cols + r*cols + c];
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
void annotate_with_yolo(Mat &img){
    float thresh = 0.25;
    Mat sized_img;
    std::cout << "Resizing img" << std::endl;
    resize(img, sized_img, Size(net.w, net.h));
    std::cout << "Resize successful" << std::endl;
    Mat final_img;
    sized_img.convertTo(final_img, CV_32FC3, 1/255.0);

    std::cout << "Converting from opencv to stb" << std::endl;
    image stb_img;
    opencv_to_stb(final_img, stb_img);
    show_image(stb_img, "converted");
    std::cout << "Result dimentions: (" << stb_img.w << ", "<<stb_img.h << ", " << stb_img.c << ")" << std::endl;


    //image im = load_image_color(input,0,0);
    //image sized = resize_image(im, net.w, net.h);
    std::cout << "Feeding img to network" << std::endl;
    float *X = stb_img.data;
    network_predict(net, X);
    get_detection_boxes(l, 1, 1, thresh, probs, boxes, 0);
    if (nms) do_nms_sort(boxes, probs, l.side*l.side*l.n, l.classes, nms);
    image im;

    draw_detections(stb_img, l.side*l.side*l.n, thresh, boxes, probs, 0, voc_names, alphabet, 20);
    show_image(stb_img, "annotated");

    std::cout << "Converting from stb to opencv" << std::endl;
    Mat annotated;
    stb_to_opencv(stb_img, annotated);
    img = annotated;

    //save_image(im, "predictions");
    //show_image(im, "predictions");

    //free_image(im);
    //free_image(sized);
#ifdef OPENCV
    //cvWaitKey(0);
    //cvDestroyAllWindows();
#endif
}


void manage_frames(VideoCapture cap, Mat &frame, bool &need_frame){
   while(true){
      cap.grab();
      if(need_frame){
        cap.retrieve(frame);
        need_frame = false;
      }
   }
 }

int main(int argc, char** argv)
{
    // Setup the network
    std::cout << "Started yolo setup..." << std::endl;
    setup_yolo("cfg/yolo.cfg", "weights/yolo.weights");
    std::cout << "yolo setup completed" << std::endl;


    // Stand-in stream
    VideoCapture cap(0);
    Mat frame;
    bool need_frame = false;
    std::thread read_thread(manage_frames, cap, std::ref(frame), std::ref(need_frame));
    read_thread.detach();

    while(true){
      // Get frame
      need_frame = true;
      while(need_frame){}

      // Run YOLO
      cvtColor(frame, frame, CV_BGR2RGB);
      annotate_with_yolo(frame);
      cvtColor(frame, frame, CV_RGB2BGR);

      // SHow
      imshow("YOLO Vission", frame);
      cvWaitKey(1);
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

	char buffer[10240];
	char buffer2[10240];
	serverIP1 = fgets(buffer, sizeof(buffer), lsofFile_p);
	serverIP2 = fgets(buffer2, sizeof(buffer2), lsofFile_p);
	std::cout << serverIP1 << std::endl;
	std::cout << serverIP2 << std::endl;
	serverPort = 4097;

	std::thread pi_1(getConnection, serverIP1, serverPort);
	pi_1.detach();
	std::thread pi_2(getConnection, serverIP2, serverPort);
	pi_2.detach();/**/
	std::cout << "Threaded Init" << std::endl;
	while(1){
		continue;
		/**/
	}


    return 0;
}
