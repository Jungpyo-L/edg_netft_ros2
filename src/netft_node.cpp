/*********************************************************************
 * Software License Agreement (BSD License)
 *********************************************************************/

#include <chrono>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

#include <boost/program_options.hpp>

#include "diagnostic_msgs/msg/diagnostic_array.hpp"
#include "geometry_msgs/msg/wrench.hpp"
#include "geometry_msgs/msg/wrench_stamped.hpp"
#include "netft_rdt_driver.h"
#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/bool.hpp"

namespace po = boost::program_options;
using namespace std::chrono_literals;

int main(int argc, char **argv)
{
  std::vector<std::string> non_ros_args;
  for (int i = 0; i < argc; ++i) {
    if (std::string(argv[i]) == "--ros-args") {
      break;
    }
    non_ros_args.emplace_back(argv[i]);
  }

  float pub_rate_hz;
  std::string address;

  po::options_description desc("Options");
  desc.add_options()
    ("help", "display help")
    ("rate", po::value<float>(&pub_rate_hz)->default_value(500.0), "set publish rate (in hertz)")
    ("wrench", "publish older Wrench message type instead of WrenchStamped")
    ("address", po::value<std::string>(&address), "IP address of NetFT box");

  po::positional_options_description positional;
  positional.add("address", 1);

  po::variables_map vm;
  try {
    const std::vector<std::string> cli_args(non_ros_args.begin() + 1, non_ros_args.end());
    po::store(
      po::command_line_parser(cli_args).options(desc).positional(positional).run(),
      vm);
    po::notify(vm);
  } catch (const po::error &error) {
    std::cerr << "Failed to parse NetFT options: " << error.what() << std::endl;
    std::cout << desc << std::endl;
    return EXIT_FAILURE;
  }

  rclcpp::init(argc, argv);
  auto node = rclcpp::Node::make_shared("netft_node");

  if (vm.count("help")) {
    std::cout << desc << std::endl;
    rclcpp::shutdown();
    return EXIT_SUCCESS;
  }

  if (!vm.count("address")) {
    std::cout << desc << std::endl;
    std::cerr << "Please specify address of NetFT" << std::endl;
    rclcpp::shutdown();
    return EXIT_FAILURE;
  }

  const bool publish_wrench = vm.count("wrench") > 0;
  if (publish_wrench) {
    RCLCPP_WARN(node->get_logger(), "Publishing NetFT data as geometry_msgs::msg::Wrench is deprecated");
  }

  auto ready_pub = node->create_publisher<std_msgs::msg::Bool>("netft_ready", 1);
  std_msgs::msg::Bool is_ready;
  std::shared_ptr<netft_rdt_driver::NetFTRDTDriver> netft;
  try {
    netft = std::make_shared<netft_rdt_driver::NetFTRDTDriver>(address);
    is_ready.data = true;
  } catch (const std::runtime_error &error) {
    RCLCPP_ERROR(node->get_logger(), "Failed to initialize NetFT driver: %s", error.what());
    is_ready.data = false;
  }
  ready_pub->publish(is_ready);

  rclcpp::Publisher<geometry_msgs::msg::Wrench>::SharedPtr wrench_pub;
  rclcpp::Publisher<geometry_msgs::msg::WrenchStamped>::SharedPtr wrench_stamped_pub;
  if (publish_wrench) {
    wrench_pub = node->create_publisher<geometry_msgs::msg::Wrench>("netft_data", 100);
  } else {
    wrench_stamped_pub =
      node->create_publisher<geometry_msgs::msg::WrenchStamped>("netft_data", 100);
  }
  auto diag_pub = node->create_publisher<diagnostic_msgs::msg::DiagnosticArray>("/diagnostics", 2);

  rclcpp::Rate pub_rate(pub_rate_hz);
  geometry_msgs::msg::WrenchStamped data;
  rclcpp::Clock system_clock(RCL_SYSTEM_TIME);
  auto last_diag_pub_time = system_clock.now();

  while (rclcpp::ok()) {
    if (netft && netft->waitForNewData()) {
      netft->getData(data);
      if (publish_wrench) {
        wrench_pub->publish(data.wrench);
      } else {
        wrench_stamped_pub->publish(data);
      }
    }

    const auto current_time = system_clock.now();
    if ((current_time - last_diag_pub_time).seconds() > 1.0) {
      diagnostic_msgs::msg::DiagnosticArray diag_array;
      diag_array.header.stamp = current_time;
      if (netft) {
        diagnostic_msgs::msg::DiagnosticStatus diag_status;
        netft->diagnostics(diag_status, current_time);
        diag_array.status.push_back(diag_status);
      }
      diag_pub->publish(diag_array);
      ready_pub->publish(is_ready);
      last_diag_pub_time = current_time;
    }

    rclcpp::spin_some(node);
    pub_rate.sleep();
  }

  rclcpp::shutdown();
  return EXIT_SUCCESS;
}
