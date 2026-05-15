#include "pool_shot_predictor.h"
#include "utils.h"
#include <opencv2/opencv.hpp>
#include <vector>
#include <cmath>
#include <algorithm>


// def find_table(image):
cv::Mat find_table(const cv::Mat& image) {
    // HSV values obtained from ColorPicker
    int hue_min = 58, hue_max = 80;
    int sat_min = 125, sat_max = 250;
    int val_min = 92, val_max = 255;

    cv::Mat hsv_image;
    cv::cvtColor(image, hsv_image, cv::COLOR_BGR2HSV);
    cv::Scalar lower(hue_min, sat_min, val_min);
    cv::Scalar upper(hue_max, sat_max, val_max);
    cv::Mat hsv_mask;
    cv::inRange(hsv_image, lower, upper, hsv_mask);

    return hsv_mask;
}


// def find_table_holes(image):
std::vector<Pt> find_table_holes(const cv::Mat& image) {
    cv::Mat kernel = cv::getStructuringElement(cv::MORPH_RECT, cv::Size(5, 5));
    cv::Mat table_erode;
    cv::erode(image, table_erode, kernel, cv::Point(-1,-1), 2);

    std::vector<std::vector<cv::Point>> contours;
    cv::findContours(table_erode, contours, cv::RETR_CCOMP, cv::CHAIN_APPROX_NONE);
    std::sort(contours.begin(), contours.end(),
              [](const std::vector<cv::Point>& a, const std::vector<cv::Point>& b) {
                  return cv::contourArea(a) > cv::contourArea(b);
              });

    cv::Rect bounding = cv::boundingRect(contours[0]);
    int x = bounding.x, y = bounding.y, w = bounding.width, h = bounding.height;

    Pt top_left(x, y);
    Pt top_cent(x + (w / 2), y);
    Pt top_right(x + w, y);
    Pt bot_left(x, y + h);
    Pt bot_cent(x + (w / 2), y + h);
    Pt bot_right(x + w, y + h);

    return {top_left, top_cent, top_right, bot_left, bot_cent, bot_right};
}


// def find_cue_ball_stick(image):
FindCueBallStickResult find_cue_ball_stick(const cv::Mat& image) {
    FindCueBallStickResult result;
    result.cue_ball_center = Pt(NAN, NAN);
    result.cue_ball_radius = NAN;
    result.stick = Pt(NAN, NAN);
    result.direction_up = -1;  // -1 = None

    cv::Mat gray, blur, thresh;
    cv::cvtColor(image, gray, cv::COLOR_BGR2GRAY);
    cv::GaussianBlur(gray, blur, cv::Size(7, 7), 1);
    cv::threshold(blur, thresh, 127, 150, cv::THRESH_BINARY);

    std::vector<std::vector<cv::Point>> contours;
    cv::findContours(thresh, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_NONE);
    std::sort(contours.begin(), contours.end(),
              [](const std::vector<cv::Point>& a, const std::vector<cv::Point>& b) {
                  return cv::contourArea(a) > cv::contourArea(b);
              });

    std::vector<cv::Point> cue_ball_contour;
    std::vector<cv::Point> stick_contour;
    bool found_cue_ball = false;
    bool found_stick = false;

    for (auto& contour : contours) {
        std::vector<cv::Point> approx;
        cv::approxPolyDP(contour, approx, 0.02 * cv::arcLength(contour, true), true);
        double area = cv::contourArea(contour);
        if ((int)approx.size() == 8 && 700 < area && area < 800) {
            cue_ball_contour = contour;
            found_cue_ball = true;
        } else if ((int)approx.size() < 8 && 300 < area && area < 3000) {
            stick_contour = contour;
            found_stick = true;
        }
    }

    if (found_cue_ball && found_stick) {
        cv::Point2f center;
        float radius;
        cv::minEnclosingCircle(cue_ball_contour, center, radius);
        result.cue_ball_center = Pt(center.x, center.y);
        result.cue_ball_radius = radius;

        cv::RotatedRect rect = cv::minAreaRect(stick_contour);
        cv::Point2f box_pts[4];
        rect.points(box_pts);
        // boxPoints order: top_left, top_right, bot_right, bot_left
        Pt top_left(box_pts[0].x, box_pts[0].y);
        Pt top_right(box_pts[1].x, box_pts[1].y);
        Pt bot_right(box_pts[2].x, box_pts[2].y);
        Pt bot_left(box_pts[3].x, box_pts[3].y);

        if (calculate_distance(top_left, top_right) < calculate_distance(top_left, bot_left)) {
            Pt stick_top_cent((top_left.first + top_right.first) / 2.0,
                              (top_left.second + top_right.second) / 2.0);
            Pt stick_bot_cent((bot_left.first + bot_right.first) / 2.0,
                              (bot_left.second + bot_right.second) / 2.0);
            if (stick_top_cent.second > result.cue_ball_center.second) {
                result.direction_up = 1;  // True
                result.stick = stick_top_cent;
            } else {
                result.direction_up = 0;  // False
                Pt stick_center(stick_top_cent.first + (stick_bot_cent.first - stick_top_cent.first) / 2.0,
                                stick_top_cent.second + (stick_bot_cent.second - stick_top_cent.second) / 2.0);
                result.stick = stick_center;
            }
        } else {
            Pt stick_top_cent((top_right.first + bot_right.first) / 2.0,
                              (top_right.second + bot_right.second) / 2.0);
            Pt stick_bot_cent((top_left.first + bot_left.first) / 2.0,
                              (top_left.second + bot_left.second) / 2.0);
            if (stick_top_cent.second > result.cue_ball_center.second) {
                result.direction_up = 1;  // True
            } else {
                result.direction_up = 0;  // False
            }
            Pt stick_center(stick_top_cent.first + (stick_bot_cent.first - stick_top_cent.first) / 2.0,
                            stick_top_cent.second + (stick_bot_cent.second - stick_top_cent.second) / 2.0);
            result.stick = stick_bot_cent;
        }
    }

    return result;
}


// def detect_target_balls(image, excluded):
DetectTargetBallsResult detect_target_balls(const cv::Mat& image, const std::vector<Pt>& excluded) {
    DetectTargetBallsResult result;
    result.ball = Pt(NAN, NAN);
    result.ball_radius = NAN;

    cv::Mat gray, blur;
    cv::cvtColor(image, gray, cv::COLOR_BGR2GRAY);
    cv::GaussianBlur(gray, blur, cv::Size(5, 5), 0);

    // detect circles in the image
    std::vector<cv::Vec3f> circles;
    cv::HoughCircles(blur, circles, cv::HOUGH_GRADIENT, 1.2, 20,
                     100, 20, 15, 15);

    // ensure at least some circles were found
    if (!circles.empty()) {
        // loop over the (x, y) coordinates and radius of the circles
        for (auto& c : circles) {
            int x = (int)std::round(c[0]);
            int y = (int)std::round(c[1]);
            int r = (int)std::round(c[2]);

            bool is_excluded = false;
            for (auto& exc : excluded) {
                double distance = calculate_distance(exc, Pt(x, y));
                if (distance < 10) {
                    is_excluded = true;
                }
            }
            if (!is_excluded) {
                result.ball = Pt(x, y);
                result.ball_radius = r;
            }
        }
    }
    return result;
}


// def get_collision_point(...)
Pt get_collision_point(const Pt& cue_ball_position,
                       double cue_ball_radius,
                       const Pt& target_ball_position,
                       double target_ball_radius,
                       const Pt& stick_position,
                       const TableLimits& table_limits,
                       bool direction_up) {

    Pt collision_point(NAN, NAN);  // None

    auto [stick_cue_min, stick_cue_max] = extend_line(stick_position, cue_ball_position, table_limits);

    std::vector<Pt> trajectory_points;
    if (direction_up) {
        trajectory_points = get_line_points(stick_position, stick_cue_min);
    } else {
        trajectory_points = get_line_points(stick_position, stick_cue_max);
    }

    for (int idx = 0; idx < (int)trajectory_points.size(); idx++) {
        Pt pt = trajectory_points[idx];
        double r = cue_ball_radius + target_ball_radius;
        double dist = calculate_distance(target_ball_position, pt);
        if (dist <= r) {
            if (idx != 0) {
                collision_point = trajectory_points[idx - 1];
            } else {
                collision_point = trajectory_points[idx];
            }
            break;
        }
    }

    return collision_point;
}


// def predict_final_position(...)
Pt predict_final_position(const Pt& target_ball_position,
                          double target_ball_radius,
                          const Pt& collision_point,
                          const std::vector<Side>& table_sides,
                          const TableLimits& table_limits,
                          bool direction_up) {

    auto [predicted_min, predicted_max] = extend_line(collision_point, target_ball_position, table_limits);

    Pt intersection_point(NAN, NAN);
    if (direction_up) {
        auto [ip, _side] = check_line_intersection(target_ball_position, predicted_min, table_sides, table_limits);
        intersection_point = ip;
    } else {
        auto [ip, _side] = check_line_intersection(target_ball_position, predicted_max, table_sides, table_limits);
        intersection_point = ip;
    }

    return intersection_point;
}


// def check_ball_in(predicted_point, table_holes, hole_radius=24):
bool check_ball_in(const Pt& predicted_point, const std::vector<Pt>& table_holes, double hole_radius) {
    for (size_t idx = 0; idx < table_holes.size(); idx++) {
        double dist = calculate_distance(predicted_point, table_holes[idx]);
        if (dist <= hole_radius) {
            return true;
        }
    }
    return false;
}


// def make_prediction(...)
MakePredictionResult make_prediction(const Pt& target_ball_position,
                                     const Pt& collision_point,
                                     const std::vector<Side>& table_sides_up,
                                     const std::vector<Side>& table_sides_down,
                                     const TableLimits& table_limits,
                                     const std::vector<Pt>& table_holes,
                                     bool direction_up) {

    Pt predicted_position(NAN, NAN);
    Pt reflected_predicted_position(NAN, NAN);
    bool is_ball_in = false;

    // target_ball_radius is not used in Python's make_prediction signature but is used inside predict_final_position
    // In Python, it's a closure variable — here we pass 0 since predict_final_position doesn't use it internally
    double target_ball_radius = 0;

    if (direction_up) {
        predicted_position = predict_final_position(target_ball_position,
                                                    target_ball_radius,
                                                    collision_point,
                                                    table_sides_up,
                                                    table_limits,
                                                    direction_up);
    } else {
        predicted_position = predict_final_position(target_ball_position,
                                                    target_ball_radius,
                                                    collision_point,
                                                    table_sides_down,
                                                    table_limits,
                                                    direction_up);
    }

    if (!std::isnan(predicted_position.first)) {
        is_ball_in = check_ball_in(predicted_position, table_holes);
        if (!is_ball_in) {
            if (direction_up) {
                auto [intersection_point, intersection_side] = check_line_intersection(target_ball_position, predicted_position, table_sides_up, table_limits);
                auto [refl0, refl1] = reflect_line(target_ball_position, intersection_point, intersection_side[0], intersection_side[1]);
                auto [rpp, _side2] = check_line_intersection(refl0, refl1, table_sides_down, table_limits);
                reflected_predicted_position = rpp;
                if (!std::isnan(intersection_point.first) && !std::isnan(reflected_predicted_position.first)) {
                    is_ball_in = check_ball_in(reflected_predicted_position, table_holes);
                }
            } else {
                auto [intersection_point, intersection_side] = check_line_intersection(target_ball_position, predicted_position, table_sides_down, table_limits);
                auto [refl0, refl1] = reflect_line(target_ball_position, intersection_point, intersection_side[0], intersection_side[1]);
                auto [rpp, _side2] = check_line_intersection(refl0, refl1, table_sides_up, table_limits);
                reflected_predicted_position = rpp;
                if (!std::isnan(intersection_point.first) && !std::isnan(reflected_predicted_position.first)) {
                    is_ball_in = check_ball_in(reflected_predicted_position, table_holes);
                    if (!is_ball_in) {
                        if (!std::isnan(intersection_point.first)) {
                            auto [reflect_intersection_point, reflect_intersection_side] = check_line_intersection(intersection_point, reflected_predicted_position, table_sides_down, table_limits);
                            auto [refl2_0, refl2_1] = reflect_line(target_ball_position, reflect_intersection_point, reflect_intersection_side[0], reflect_intersection_side[1]);
                            auto [rpp2, reflect_predicted_side] = check_line_intersection(refl2_0, refl2_1, table_sides_up, table_limits);
                            reflected_predicted_position = rpp2;
                            if (!std::isnan(intersection_point.first) && !std::isnan(reflected_predicted_position.first)) {
                                is_ball_in = check_ball_in(reflected_predicted_position, table_holes);
                                if (is_ball_in) {
                                    if (reflect_intersection_side[1].first == reflect_intersection_side[1].first &&
                                        reflect_intersection_side[1].second == reflect_intersection_side[1].second) {
                                        predicted_position = reflected_predicted_position;
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    return {predicted_position, reflected_predicted_position, is_ball_in};
}


// def draw_prediction(...)
void draw_prediction(cv::Mat& frame,
                     const Pt& cue_ball_position,
                     double cue_ball_radius,
                     const Pt& collision_point,
                     const Pt& predicted_position,
                     const Pt& reflected_predicted_position,
                     bool is_ball_in,
                     const TableLimits& table_limits) {

    cv::Scalar color;
    std::string text;
    if (is_ball_in) {
        color = cv::Scalar(0, 255, 0);
        text = "Prediction: IN";
    } else {
        color = cv::Scalar(0, 0, 255);
        text = "Prediction: OUT";
    }

    double xmin = table_limits[0], ymin = table_limits[1];
    double xmax = table_limits[2], ymax = table_limits[3];

    cv::line(frame, cv::Point((int)cue_ball_position.first, (int)cue_ball_position.second),
             cv::Point((int)collision_point.first, (int)collision_point.second), color, 2);
    cv::circle(frame, cv::Point((int)collision_point.first, (int)collision_point.second),
               (int)cue_ball_radius, color, cv::FILLED);
    cv::line(frame, cv::Point((int)collision_point.first, (int)collision_point.second),
             cv::Point((int)predicted_position.first, (int)predicted_position.second), color, 2);
    cv::circle(frame, cv::Point((int)predicted_position.first, (int)predicted_position.second),
               (int)cue_ball_radius, color, cv::FILLED);

    if (!std::isnan(reflected_predicted_position.first)) {
        cv::line(frame, cv::Point((int)predicted_position.first, (int)predicted_position.second),
                 cv::Point((int)reflected_predicted_position.first, (int)reflected_predicted_position.second), color, 2);
        cv::circle(frame, cv::Point((int)reflected_predicted_position.first, (int)reflected_predicted_position.second),
                   (int)cue_ball_radius, color, cv::FILLED);
    }

    if (collision_point.first < (xmax - xmin) / 2.0) {
        cv::rectangle(frame,
                      cv::Point((int)collision_point.first + 50, (int)collision_point.second - 15),
                      cv::Point((int)collision_point.first + 250, (int)collision_point.second + 10),
                      color, -1);
        cv::putText(frame, text,
                    cv::Point((int)collision_point.first + 95, (int)collision_point.second),
                    cv::FONT_HERSHEY_COMPLEX_SMALL, 0.7, cv::Scalar(255, 255, 255), 1);
    } else {
        cv::rectangle(frame,
                      cv::Point((int)collision_point.first - 250, (int)collision_point.second - 15),
                      cv::Point((int)collision_point.first - 50, (int)collision_point.second + 10),
                      color, -1);
        cv::putText(frame, text,
                    cv::Point((int)collision_point.first - 210, (int)collision_point.second),
                    cv::FONT_HERSHEY_COMPLEX_SMALL, 0.7, cv::Scalar(255, 255, 255), 1);
    }
}
