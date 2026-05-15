#include <opencv2/opencv.hpp>
#include <iostream>
#include <string>
#include <vector>
#include <getopt.h>

#include "pool_shot_processor.h"

static void print_usage(const char* prog) {
    std::cerr << "Usage: " << prog << " [OPTIONS]\n"
              << "  -v, --video <path>   Video file path (default: video/Shot-Predictor-Video.mp4)\n"
              << "  -c, --camera <url>   IP camera stream URL\n"
              << "  -h, --help           Show this help message\n";
}

struct CalibrationUIState {
    std::vector<cv::Point> holes;
    bool table_color_picked;
    cv::Scalar table_hsv;
    cv::Mat base_frame;
    cv::Mat display_frame;
};

static void draw_calibration_overlay(CalibrationUIState& state) {
    state.display_frame = state.base_frame.clone();

    static const char* hole_labels[6] = {
        "Top-left", "Top-middle", "Top-right",
        "Bottom-left", "Bottom-middle", "Bottom-right"
    };

    for (size_t i = 0; i < state.holes.size(); ++i) {
        cv::circle(state.display_frame, state.holes[i], 8, cv::Scalar(0, 255, 255), -1);
        cv::putText(state.display_frame, hole_labels[i], state.holes[i] + cv::Point(12, -8),
                    cv::FONT_HERSHEY_SIMPLEX, 0.55, cv::Scalar(0, 255, 255), 2);
    }

    std::string step_text;
    if (state.holes.size() < 6) {
        step_text = "Click hole " + std::to_string(state.holes.size() + 1) + "/6";
    } else if (!state.table_color_picked) {
        step_text = "Click table felt color sample";
    } else {
        step_text = "Press Enter to start (right-click to undo)";
    }

    // Draw a 70% transparent black rectangle
    cv::Mat overlay;
    state.display_frame.copyTo(overlay);
    cv::rectangle(overlay, cv::Point(10, 10), cv::Point(740, 96), cv::Scalar(0, 0, 0), -1);
    double alpha = 0.7; // 70% transparency
    cv::addWeighted(overlay, alpha, state.display_frame, 1 - alpha, 0, state.display_frame);
    cv::putText(state.display_frame,
                "Order: TL, TM, TR, BL, BM, BR | Left-click add, Right-click undo",
                cv::Point(20, 42), cv::FONT_HERSHEY_SIMPLEX, 0.58, cv::Scalar(255, 255, 255), 1);
    cv::putText(state.display_frame, step_text,
                cv::Point(20, 72), cv::FONT_HERSHEY_SIMPLEX, 0.68, cv::Scalar(0, 255, 0), 2);

    if (state.table_color_picked) {
        cv::Mat hsv_patch(20, 20, CV_8UC3, cv::Scalar(state.table_hsv[0], state.table_hsv[1], state.table_hsv[2]));
        cv::Mat bgr_patch;
        cv::cvtColor(hsv_patch, bgr_patch, cv::COLOR_HSV2BGR);
        cv::Vec3b preview_bgr_v = bgr_patch.at<cv::Vec3b>(0, 0);
        cv::Scalar preview_bgr(preview_bgr_v[0], preview_bgr_v[1], preview_bgr_v[2]);
        cv::rectangle(state.display_frame, cv::Point(760, 18), cv::Point(820, 78), preview_bgr, -1);
        cv::putText(state.display_frame, "Table color", cv::Point(830, 55),
                    cv::FONT_HERSHEY_SIMPLEX, 0.55, cv::Scalar(255, 255, 255), 1);
    }
}

static void on_calibration_mouse(int event, int x, int y, int /*flags*/, void* userdata) {
    auto* state = static_cast<CalibrationUIState*>(userdata);
    if (state == nullptr) {
        return;
    }

    if (event == cv::EVENT_LBUTTONDOWN) {
        if (state->holes.size() < 6) {
            state->holes.push_back(cv::Point(x, y));
        } else if (!state->table_color_picked) {
            if (x < 0 || y < 0 || x >= state->base_frame.cols || y >= state->base_frame.rows) {
                return;
            }
            cv::Vec3b bgr = state->base_frame.at<cv::Vec3b>(y, x);
            cv::Mat bgr_mat(1, 1, CV_8UC3, cv::Scalar(bgr[0], bgr[1], bgr[2]));
            cv::Mat hsv_mat;
            cv::cvtColor(bgr_mat, hsv_mat, cv::COLOR_BGR2HSV);
            cv::Vec3b hsv = hsv_mat.at<cv::Vec3b>(0, 0);
            state->table_hsv = cv::Scalar(hsv[0], hsv[1], hsv[2]);
            state->table_color_picked = true;
        }
        draw_calibration_overlay(*state);
    }

    if (event == cv::EVENT_RBUTTONDOWN) {
        if (state->table_color_picked) {
            state->table_color_picked = false;
        } else if (!state->holes.empty()) {
            state->holes.pop_back();
        }
        draw_calibration_overlay(*state);
    }
}

static bool run_calibration(const cv::Mat& frame, CalibrationData& calibration) {
    CalibrationUIState state;
    state.holes.clear();
    state.table_color_picked = false;
    state.base_frame = frame.clone();
    state.display_frame = frame.clone();

    const std::string window_name = "Calibration";
    cv::namedWindow(window_name, cv::WINDOW_NORMAL);
    cv::setMouseCallback(window_name, on_calibration_mouse, &state);

    draw_calibration_overlay(state);

    while (true) {
        cv::imshow(window_name, state.display_frame);
        int key = cv::waitKey(20) & 0xFF;

        if (key == 27 || key == 'q') {
            cv::destroyWindow(window_name);
            return false;
        }

        if ((key == 13 || key == 10) && state.holes.size() == 6 && state.table_color_picked) {
            calibration.table_holes.clear();
            for (const auto& hole : state.holes) {
                calibration.table_holes.push_back(Pt(hole.x, hole.y));
            }
            calibration.table_hsv = state.table_hsv;
            calibration.has_table_hsv = true;
            cv::destroyWindow(window_name);
            return true;
        }
    }
}

int main(int argc, char** argv) {
    std::string video_path = "video/Shot-Predictor-Video.mp4";
    std::string camera_url;

    static struct option long_options[] = {
        {"video",  required_argument, nullptr, 'v'},
        {"camera", required_argument, nullptr, 'c'},
        {"help",   no_argument,       nullptr, 'h'},
        {nullptr,  0,                 nullptr,  0 }
    };

    int opt;
    while ((opt = getopt_long(argc, argv, "v:c:h", long_options, nullptr)) != -1) {
        switch (opt) {
            case 'v':
                video_path = optarg;
                break;
            case 'c':
                camera_url = optarg;
                break;
            case 'h':
                print_usage(argv[0]);
                return 0;
            default:
                print_usage(argv[0]);
                return 1;
        }
    }

    // Open either the IP camera stream or the video file
    cv::VideoCapture cap;
    if (!camera_url.empty()) {
        cap.open(camera_url);
        if (!cap.isOpened()) {
            std::cerr << "Error: Could not open IP camera stream: " << camera_url << std::endl;
            return -1;
        }
    } else {
        cap.open(video_path);
        if (!cap.isOpened()) {
            std::cerr << "Error: Could not open video file: " << video_path << std::endl;
            return -1;
        }
    }

    int fps = (int)cap.get(cv::CAP_PROP_FPS);
    if (fps <= 0) fps = 30;  // default for streams with unknown fps

    int resized_w = 1280, resized_h = 720;

    int fourcc = cv::VideoWriter::fourcc('X', 'V', 'I', 'D');
    cv::VideoWriter output("prediction.avi", fourcc, fps, cv::Size(resized_w, resized_h));

    cv::Mat frame;
    if (!cap.read(frame)) {
        std::cerr << "Error: Could not read first frame for calibration." << std::endl;
        return -1;
    }

    cv::resize(frame, frame, cv::Size(resized_w, resized_h));

    CalibrationData calibration;
    if (!run_calibration(frame, calibration)) {
        std::cerr << "Calibration cancelled." << std::endl;
        return 0;
    }

    PoolShotProcessor processor(calibration);

    while (true) {
        bool ret = cap.read(frame);
        if (!ret) {
            break;
        }

        cv::resize(frame, frame, cv::Size(resized_w, resized_h));

        processor.process_frame(frame);

        cv::imshow("Pool", frame);

        output.write(frame);

        if ((cv::waitKey(fps) & 0xFF) == 'q') {
            break;
        }
    }

    cap.release();
    output.release();

    return 0;
}
