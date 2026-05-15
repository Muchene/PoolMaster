#include "pool_shot_processor.h"
#include <algorithm>
#include <cmath>

PoolShotProcessor::PoolShotProcessor(const CalibrationData& calibration)
        : table_xmin(0), table_ymin(0), table_xmax(0), table_ymax(0),
            calibrated_table_holes(calibration.table_holes),
            table_hsv_lower(0, 0, 0),
            table_hsv_upper(179, 255, 255),
            use_table_hsv_mask(calibration.has_table_hsv),
      is_moving(true),
      cue_ball_position(NAN, NAN),
      cue_ball_radius(NAN),
      target_ball_position(NAN, NAN),
      target_ball_radius(NAN),
      stick_position(NAN, NAN),
      collision_point(NAN, NAN),
      predicted_position(NAN, NAN),
      reflected_predicted_position(NAN, NAN),
      is_ball_in(false),
      direction_up(-1),
      prediction_done(false) {

    if (calibrated_table_holes.size() == 6) {
        table_xmin = std::min(calibrated_table_holes[0].first, calibrated_table_holes[3].first);
        table_ymin = std::min(calibrated_table_holes[0].second, calibrated_table_holes[2].second);
        table_xmax = std::max(calibrated_table_holes[2].first, calibrated_table_holes[5].first);
        table_ymax = std::max(calibrated_table_holes[3].second, calibrated_table_holes[5].second);
        is_moving = false;
    }

    if (use_table_hsv_mask) {
        const int hue_tol = 15;
        const int sat_tol = 60;
        const int val_tol = 60;

        int h = static_cast<int>(calibration.table_hsv[0]);
        int s = static_cast<int>(calibration.table_hsv[1]);
        int v = static_cast<int>(calibration.table_hsv[2]);

        table_hsv_lower = cv::Scalar(std::max(0, h - hue_tol),
                                     std::max(0, s - sat_tol),
                                     std::max(0, v - val_tol));
        table_hsv_upper = cv::Scalar(std::min(179, h + hue_tol),
                                     std::min(255, s + sat_tol),
                                     std::min(255, v + val_tol));
    }
}

void PoolShotProcessor::process_frame(cv::Mat& frame) {
        
    if (calibrated_table_holes.size() != 6) {
        return;
    }

    Pt table_top_left = calibrated_table_holes[0];
    Pt table_top_right = calibrated_table_holes[2];
    Pt table_bot_left = calibrated_table_holes[3];
    Pt table_bot_right = calibrated_table_holes[5];

    // table_sides as vector of Side (array of 2 Pt)
    Side table_top = {Pt(table_top_left.first, table_top_left.second), Pt(table_top_right.first, table_top_right.second)};
    Side table_bot = {Pt(table_bot_left.first, table_bot_left.second), Pt(table_bot_right.first, table_bot_right.second)};
    Side table_left = {Pt(table_top_left.first, table_top_left.second), Pt(table_bot_left.first, table_bot_left.second)};
    Side table_right = {Pt(table_top_right.first, table_top_right.second), Pt(table_bot_right.first, table_bot_right.second)};

    // Draw the rectangle defined by table sides
        cv::Scalar rect_color(0, 255, 0); // Green, change as needed
    int thickness = 2;
    // Top
    cv::line(frame, cv::Point((int)table_top_left.first, (int)table_top_left.second),
                    cv::Point((int)table_top_right.first, (int)table_top_right.second), rect_color, thickness);
    // Right
    cv::line(frame, cv::Point((int)table_top_right.first, (int)table_top_right.second),
                    cv::Point((int)table_bot_right.first, (int)table_bot_right.second), rect_color, thickness);
    // Bottom
    cv::line(frame, cv::Point((int)table_bot_right.first, (int)table_bot_right.second),
                    cv::Point((int)table_bot_left.first, (int)table_bot_left.second), rect_color, thickness);
    // Left
    cv::line(frame, cv::Point((int)table_bot_left.first, (int)table_bot_left.second),
                    cv::Point((int)table_top_left.first, (int)table_top_left.second), rect_color, thickness);

    std::vector<Side> table_sides = {table_left, table_top, table_right, table_bot};
    std::vector<Side> table_sides_up = {table_left, table_top, table_right};
    std::vector<Side> table_sides_down = {table_left, table_bot, table_right};

    TableLimits table_limits = {table_xmin, table_ymin, table_xmax, table_ymax};

    // Build a rectangular table ROI from calibrated pocket points.
    cv::Mat table_mask = cv::Mat::zeros(frame.size(), CV_8UC1);
    cv::rectangle(table_mask,
                  cv::Point((int)table_top_left.first, (int)table_top_left.second),
                  cv::Point((int)table_bot_right.first, (int)table_bot_right.second),
                  cv::Scalar(255), -1);

    // Use only the rectangular ROI so ball pixels are preserved inside the table area.
    // The felt color (table_hsv) is kept for potential future use but must NOT be applied
    // here — masking to felt color would zero out the balls before detection.
    cv::Mat roi_frame;
    frame.copyTo(roi_frame, table_mask);

    // Always recalculate and draw prediction every frame
    FindCueBallStickResult cbs = find_cue_ball_stick(roi_frame);
    Pt ball = cbs.cue_ball_center;
    double ball_radius = cbs.cue_ball_radius;
    Pt stick = cbs.stick;
    int direction = cbs.direction_up;

    // set cue_ball
    if (!std::isnan(ball.first)) {
        cue_ball_position = ball;
        cue_ball_radius = (int)ball_radius;
    }

    // set stick and direction
    if (!std::isnan(stick.first) && direction != -1) {
        stick_position = stick;
        direction_up = direction;
    }

    // set target_ball
    if (!std::isnan(ball.first) && !std::isnan(cue_ball_position.first)) {
        std::vector<Pt> excluded = calibrated_table_holes;
        excluded.push_back(cue_ball_position);
        DetectTargetBallsResult tbr = detect_target_balls(roi_frame, excluded);
        target_ball_position = tbr.ball;
        target_ball_radius = tbr.ball_radius;
    }

    // Recalculate prediction if all required positions are valid
    if (!std::isnan(cue_ball_position.first) && !std::isnan(target_ball_position.first) && !std::isnan(stick_position.first)) {
        Pt collision = get_collision_point(cue_ball_position, cue_ball_radius,
                                          target_ball_position, target_ball_radius,
                                          stick_position, table_limits, direction_up == 1);

        if (!std::isnan(collision.first)) {
            collision_point = collision;
            MakePredictionResult pred = make_prediction(target_ball_position, collision_point,
                                                       table_sides_up, table_sides_down,
                                                       table_limits, calibrated_table_holes, direction_up == 1);
            predicted_position = pred.predicted_position;
            reflected_predicted_position = pred.reflected_predicted_position;
            is_ball_in = pred.is_ball_in;
        }
    }

    // Always draw prediction overlay
    draw_prediction(frame, cue_ball_position, cue_ball_radius, collision_point,
                    predicted_position, reflected_predicted_position, is_ball_in, table_limits);
}
