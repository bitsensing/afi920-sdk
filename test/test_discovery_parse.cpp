/**
 * @file test_discovery_parse.cpp
 * @brief Unit test: Discovery response parsing and the interface generation
 *
 * if_version exists from interface v1.2.0 on. Before it driver_hash exists
 * only in v1.0.x responses and the m72_* keys only in v1.1.0 ones. The v1.0.x
 * response is the one a firmware 3.0.0 sensor sent.
 */
#include "discovery/discovery.h"
#include "legacy_vectors.h"
#include "test_common.h"

#include <cstdint>
#include <cstring>
#include <string>

using namespace afi;

static int parse_json(const std::string& json, AfiSensorInfo& out) {
    return Discovery::ParseResponse(reinterpret_cast<const uint8_t*>(json.data()),
                                    json.size(), out);
}

TEST(legacy_v1_0_response) {
    const std::vector<uint8_t> rsp = legacy_file("discovery_rsp.bin");
    CHECK(rsp.size() > 16);
    AfiSensorInfo info;
    CHECK(Discovery::ParseResponse(rsp.data() + 16, rsp.size() - 16, info) == 0);
    CHECK(info.generation == AfiInterfaceGeneration::kV1_0);
    CHECK(info.software_version == "3.0.0");
    CHECK(info.detection_protocol == "tcp" && info.detection_port == 30509);
    CHECK(info.ip == "192.168.10.210");
    PASS("legacy_v1_0_response");
}

TEST(v110_response_has_m72_keys) {
    AfiSensorInfo info;
    CHECK(parse_json(R"({"return_code":0,"data":{"software_version":"3.1.1",)"
                     R"("fw_hash":"f6c38c30","m72_ptp_state":"SLAVE"}})", info) == 0);
    CHECK(info.generation == AfiInterfaceGeneration::kV1_1);
    PASS("v110_response_has_m72_keys");
}

TEST(v120_response_has_if_version) {
    AfiSensorInfo info;
    CHECK(parse_json(R"({"return_code":0,"data":{"software_version":"3.1.2",)"
                     R"("if_version":"1.2.0","m72_ptp_state":"SLAVE"}})", info) == 0);
    CHECK(info.if_version == "1.2.0");
    CHECK(info.generation == AfiInterfaceGeneration::kV1_2);
    CHECK(info.vlan_id == 0);
    CHECK(parse_json(R"({"return_code":0,"data":{"if_version":"1.2.0","vlan_id":4094}})",
                     info) == 0);
    CHECK(info.vlan_id == 4094);
    PASS("v120_response_has_if_version");
}

TEST(v130_response_reports_the_pmoi_endpoint) {
    // The objects_* keys come only when the radar opened the PMOI endpoint.
    AfiSensorInfo info;
    CHECK(parse_json(R"({"return_code":0,"data":{"if_version":"1.3.0",)"
                     R"("host_ip":"192.168.10.100","objects_port":30512,)"
                     R"("objects_protocol":"tcp","objects_ip":"192.168.10.100"}})",
                     info) == 0);
    CHECK(info.generation == AfiInterfaceGeneration::kV1_2);
    CHECK(info.has_objects && info.objects_port == 30512);
    CHECK(info.objects_protocol == "tcp" && info.objects_ip == "192.168.10.100");

    AfiSensorInfo closed;
    CHECK(parse_json(R"({"return_code":0,"data":{"if_version":"1.3.0"}})", closed) == 0);
    CHECK(!closed.has_objects && closed.objects_port == 0 && closed.objects_protocol.empty());
    PASS("v130_response_reports_the_pmoi_endpoint");
}

TEST(pmoi_members_follow_the_v2_2_members) {
    // AfiSensorInfo appends later members, so the v2.2.0 members keep their
    // order and offsets.
    const auto at = [](const void* member) { return reinterpret_cast<uintptr_t>(member); };
    AfiSensorInfo info;
    CHECK(at(&info.has_objects) > at(&info.generation));
    CHECK(at(&info.objects_port) > at(&info.generation));
    CHECK(at(&info.objects_protocol) > at(&info.generation));
    CHECK(at(&info.objects_ip) > at(&info.generation));
    PASS("pmoi_members_follow_the_v2_2_members");
}

TEST(generation_unknown_without_either_key) {
    AfiSensorInfo info;
    CHECK(parse_json(R"({"return_code":0,"data":{"software_version":"0.0.0"}})", info) == 0);
    CHECK(info.generation == AfiInterfaceGeneration::kUnknown);
    PASS("generation_unknown_without_either_key");
}

TEST_MAIN("Discovery Parse Tests")
