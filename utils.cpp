#include "utils.h"
#include <cmath>
#include <algorithm>
#include <map>
#include <vector>
#include <numeric>

// def calculate_distance(point1, point2):
double calculate_distance(const Pt& point1, const Pt& point2) {
    double x1 = point1.first, y1 = point1.second;
    double x2 = point2.first, y2 = point2.second;

    double distance = std::pow((x2 - x1) * (x2 - x1) + (y2 - y1) * (y2 - y1), 0.5);
    return distance;
}


// def extend_line(point1, point2, limits):
std::pair<Pt, Pt> extend_line(const Pt& point1, const Pt& point2,
                              const TableLimits& limits) {
    double x1 = point1.first, y1 = point1.second;
    double x2 = point2.first, y2 = point2.second;
    double xmin = limits[0], ymin = limits[1], xmax = limits[2], ymax = limits[3];

    double x_min, x_max, y_min, y_max;

    if (x1 == x2) {  // vertical line
        x_min = x1;
        x_max = x1;
        y_min = std::max(ymin, std::min(y1, y2));
        y_max = std::min(ymax, std::max(y1, y2));
    } else if (y1 == y2) {  // horizontal line
        x_min = std::max(xmin, std::min(x1, x2));
        x_max = std::min(xmax, std::max(x1, x2));
        y_min = y1;
        y_max = y1;
    } else {  // non-vertical, non-horizontal line
        // calculate the slope and y-intercept of the line
        double m = (y2 - y1) / (x2 - x1);
        double b = y1 - m * x1;

        x_min = std::max(xmin, (ymin - b) / m);
        x_max = std::min(xmax, (ymax - b) / m);
        y_min = std::max(ymin, m * xmin + b);
        y_max = std::min(ymax, m * xmax + b);

        if (x1 > x2 && y1 < y2) {
            x_min = (ymin - b) / m;
            x_max = (ymax - b) / m;
            y_min = ymin;
            y_max = ymax;
        }
    }

    // return the extended line as two points
    return {Pt((int)x_min, (int)y_min), Pt((int)x_max, (int)y_max)};
}


// def get_line_points(point1, point2):
std::vector<Pt> get_line_points(const Pt& point1, const Pt& point2) {
    // Get the coordinates of the two points
    double x1 = point1.first, y1 = point1.second;
    double x2 = point2.first, y2 = point2.second;

    // Calculate the slope and y-intercept of the lines
    double slope;
    if ((x2 - x1) == 0) {
        slope = 0;
    } else {
        slope = (y2 - y1) / (x2 - x1);
    }
    double y_intercept = y1 - slope * x1;

    // Determine the number of points needed and the x increment
    int num_points = (int)std::max(std::abs(x2 - x1), std::abs(y2 - y1));
    double x_increment = (x2 - x1) / num_points;

    // Generate the list of points on the line
    std::vector<Pt> line_points;
    for (int i = 0; i <= num_points; i++) {
        int x = (int)(x1 + i * x_increment);
        int y = (int)(slope * x + y_intercept);
        line_points.push_back(Pt(x, y));
    }

    // list(dict.fromkeys(line_points)) — remove duplicates preserving order
    std::vector<Pt> unique_points;
    std::map<std::pair<int,int>, bool> seen;
    for (auto& p : line_points) {
        auto key = std::make_pair((int)p.first, (int)p.second);
        if (seen.find(key) == seen.end()) {
            seen[key] = true;
            unique_points.push_back(p);
        }
    }

    return unique_points;
}


// def get_slope_intercept(point1, point2):
std::pair<double, double> get_slope_intercept(const Pt& point1, const Pt& point2) {
    double x1 = point1.first, y1 = point1.second;
    double x2 = point2.first, y2 = point2.second;

    double slope, intercept;

    if (x1 == x2) {  // Vertical Line
        slope = NAN;  // None in Python
        intercept = x1;
    } else if (y1 == y2) {  // Horizontal Line
        slope = 0;
        intercept = y1;
    } else {  // Regular Line
        slope = (y2 - y1) / (x2 - x1);
        intercept = y1 - slope * x1;
    }
    return {slope, intercept};
}


// def get_line_intersection(point1, point2, point3, point4):
Pt get_line_intersection(const Pt& point1, const Pt& point2,
                         const Pt& point3, const Pt& point4) {
    auto [slope1, intercept1] = get_slope_intercept(point1, point2);
    auto [slope2, intercept2] = get_slope_intercept(point3, point4);

    double x, y;

    if ((std::isnan(slope1) && std::isnan(slope2)) ||
        (!std::isnan(slope1) && !std::isnan(slope2) && slope1 == slope2)) {
        // The lines are parallel and do not intersect
        x = NAN;
        y = NAN;
    } else if (std::isnan(slope1)) {
        // First line is vertical
        x = intercept1;
        y = slope2 * x + intercept2;
    } else if (std::isnan(slope2)) {
        // Second line is vertical
        x = intercept2;
        y = slope1 * x + intercept1;
    } else if (slope1 == 0) {
        // First line is horizontal
        y = point1.second;
        x = (y - intercept2) / slope2;
    } else if (slope2 == 0) {
        // Second line is horizontal
        y = point3.second;
        x = (y - intercept1) / slope1;
    } else {
        // Calculate the intersection point of the two lines
        x = (intercept2 - intercept1) / (slope1 - slope2);
        y = slope1 * x + intercept1;
    }

    return Pt(x, y);
}


// def check_line_intersection(start_point, end_point, table_sides, table_limits, offset=1):
std::pair<Pt, Side> check_line_intersection(const Pt& start_point, const Pt& end_point,
                                            const std::vector<Side>& table_sides,
                                            const TableLimits& table_limits,
                                            double offset) {
    double x_min = table_limits[0], y_min = table_limits[1];
    double x_max = table_limits[2], y_max = table_limits[3];

    for (size_t idx = 0; idx < table_sides.size(); idx++) {
        Pt table_side_start = table_sides[idx][0];
        Pt table_side_end = table_sides[idx][1];

        Pt intersection_point = get_line_intersection(start_point, end_point, table_side_start, table_side_end);

        if (!std::isnan(intersection_point.first) && !std::isnan(intersection_point.second)) {
            double x = intersection_point.first;
            double y = intersection_point.second;

            if ((x_min - offset) <= x && x <= (x_max + offset) &&
                (y_min - offset) <= y && y <= (y_max + offset)) {
                return {intersection_point, table_sides[idx]};
            }
        }
    }

    // Return None, None equivalent — NaN point and empty side
    Pt none_pt(NAN, NAN);
    Side none_side = {Pt(NAN, NAN), Pt(NAN, NAN)};
    return {none_pt, none_side};
}


// def reflect_line(point1, point2, point3, point4):
std::pair<Pt, Pt> reflect_line(const Pt& point1, const Pt& point2,
                               const Pt& point3, const Pt& point4) {
    // Calculate the intersection point of the two lines
    Pt intersection_point = get_line_intersection(point1, point2, point3, point4);

    // ray_line = (point1, point2)
    // surface_line = (point3, point4)

    // Calculate the direction vector of the ray
    // ray_dir = np.array(ray_line[1]) - np.array(ray_line[0])
    double ray_dir_x = point2.first - point1.first;
    double ray_dir_y = point2.second - point1.second;

    // Calculate the normal vector of the surface
    // surface_dir = np.array(surface_line[1]) - np.array(surface_line[0])
    double surface_dir_x = point4.first - point3.first;
    double surface_dir_y = point4.second - point3.second;
    // surface_normal = np.array([-surface_dir[1], surface_dir[0]])
    double surface_normal_x = -surface_dir_y;
    double surface_normal_y = surface_dir_x;

    // Calculate the reflection line
    // reflection_dir = ray_dir - 2 * np.dot(ray_dir, surface_normal) / np.dot(surface_normal, surface_normal) * surface_normal
    double dot_ray_normal = ray_dir_x * surface_normal_x + ray_dir_y * surface_normal_y;
    double dot_normal_normal = surface_normal_x * surface_normal_x + surface_normal_y * surface_normal_y;
    double factor = 2.0 * dot_ray_normal / dot_normal_normal;
    double reflection_dir_x = ray_dir_x - factor * surface_normal_x;
    double reflection_dir_y = ray_dir_y - factor * surface_normal_y;

    // reflection_line = (intersection_point, intersection_point + reflection_dir*100)
    Pt reflection_end(intersection_point.first + reflection_dir_x * 100,
                      intersection_point.second + reflection_dir_y * 100);

    return {intersection_point, reflection_end};
}
