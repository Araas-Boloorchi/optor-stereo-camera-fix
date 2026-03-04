#include <iostream>
#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <sys/time.h>
#include <unistd.h>

#include <opencv2/core/core.hpp>
#include <opencv2/highgui/highgui.hpp>

// Optor SDK headers
#include "optorcam.h"
#include "optorimu.h"
#include "optorusb.h"

using namespace std;
using namespace cv;

bool close_img_viewer = false;
bool visensor_Close_IMU_viewer = false;

// Thread to show OpenCV stereo images
void *opencv_showimg(void *) {
  int w = visensor_img_width();
  int h = visensor_img_height();

  Mat img_left(Size(w, h), CV_8UC1);
  double left_timestamp;

  Mat img_right(Size(w, h), CV_8UC1);
  double right_timestamp;

  visensor_imudata img_imudata;

  while (!close_img_viewer) {
    // Show left camera
    if (visensor_is_leftcam_open()) {
      if (visensor_is_left_img_new()) {
        visensor_get_left_latest_img(img_left.data, &left_timestamp,
                                     &img_imudata);
        imshow("Optor Camera", img_left);
      }
    }

    // Show right camera (if available as separate device)
    if (visensor_is_rightcam_open()) {
      if (visensor_is_right_img_new()) {
        visensor_get_right_latest_img(img_right.data, &right_timestamp, NULL);
        imshow("Optor Right", img_right);
      }
    }
    waitKey(1);
  }
  pthread_exit(NULL);
}

// Thread to print IMU data
void *show_imuData(void *) {
  visensor_imudata imudata;
  while (!visensor_Close_IMU_viewer) {
    if (visensor_imu_have_fresh_data()) {
      visensor_get_imudata_latest(&imudata);
      printf(
          "IMU Time: %8.6f | Gyr(x,y,z): %8.4f, %8.4f, %8.4f | Acc(x,y,z): "
          "%8.4f, %8.4f, %8.4f | Quat(w,x,y,z): %8.4f, %8.4f, %8.4f, %8.4f\n",
          imudata.timestamp, imudata.rx, imudata.ry, imudata.rz, imudata.ax,
          imudata.ay, imudata.az, imudata.qw, imudata.qx, imudata.qy,
          imudata.qz);
    }
    usleep(100);
  }
  pthread_exit(NULL);
}

int main(int argc, char *argv[]) {
  visensor_load_settings("../optor_VISensor_Setups.txt");

  printf("Image resolution: %d x %d\n", visensor_img_width(),
         visensor_img_height());

  // Start Cameras
  int r = visensor_Start_Cameras();
  if (r < 0) {
    printf("Opening cameras failed. Ensure the Optor device is plugged in and "
           "has correct permissions.\r\n");
    return r;
  }

  printf("Cameras started (return code: %d).\n", r);
  printf("Left camera: %s\n",
         visensor_is_leftcam_open() ? "OPEN" : "NOT FOUND");
  printf("Right camera: %s\n",
         visensor_is_rightcam_open() ? "OPEN" : "NOT FOUND");

  // Start IMU
  int fd = visensor_Start_IMU();
  if (fd < 0) {
    printf("Opening IMU port failed.\r\n");
  } else {
    printf("IMU port opened successfully.\r\n");
  }

  usleep(100000); // 100ms wait

  // Start threads
  pthread_t showimg_thread, showimu_thread;

  if (pthread_create(&showimg_thread, NULL, opencv_showimg, NULL))
    printf("Failed to create thread opencv_showimg\n");

  if (pthread_create(&showimu_thread, NULL, show_imuData, NULL))
    printf("Failed to create thread show_imuData\n");

  printf("\n>>> Stereo Camera and IMU feeds are running. Press Ctrl+C to "
         "stop. <<<\n\n");

  while (1) {
    sleep(1);
  }

  close_img_viewer = true;
  visensor_Close_IMU_viewer = true;

  if (showimg_thread != 0)
    pthread_join(showimg_thread, NULL);
  if (showimu_thread != 0)
    pthread_join(showimu_thread, NULL);

  visensor_Close_Cameras();
  visensor_Close_IMU();

  return 0;
}
