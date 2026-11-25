/**
 * @file channel_ops.cpp
 * @brief Módulo: operaciones con los canales de color (menú Edición › Canales).
 *
 * El trabajo se hace en cvcore/channels.h; aquí solo se declaran los
 * parámetros. Los canales se nombran como los ve el usuario (R, G, B, A).
 */
#include <algorithm>
#include <array>

#include "cvcore/channels.h"
#include "cvcore/registry.h"

namespace {

using namespace cvcore;

/// Extrae un canal como imagen en grises.
class ExtractChannel final : public Operation {
public:
    std::string id() const override { return "channels.extract"; }
    std::string menu() const override { return "edit/channels"; }
    std::string label() const override { return "Extract channel"; }
    int order() const override { return 10; }
    std::vector<ParamSpec> params() const override {
        return {ParamSpec::choice("channel", "Channel", {"Red", "Green", "Blue", "Alpha"}, 0)};
    }
    cv::Mat apply(const cv::Mat& in, const ParamValues& p) const override {
        return extractChannel(in, static_cast<Channel>(std::clamp(getInt(p, "channel"), 0, 3)));
    }
};

/// Invierte los canales elegidos.
class InvertChannels final : public Operation {
public:
    std::string id() const override { return "channels.invert"; }
    std::string menu() const override { return "edit/channels"; }
    std::string label() const override { return "Invert channels"; }
    int order() const override { return 20; }
    std::vector<ParamSpec> params() const override {
        return {
            ParamSpec::boolean("red", "Red", true),
            ParamSpec::boolean("green", "Green", true),
            ParamSpec::boolean("blue", "Blue", true),
            ParamSpec::boolean("alpha", "Alpha", false),
        };
    }
    cv::Mat apply(const cv::Mat& in, const ParamValues& p) const override {
        const int mask = (getBool(p, "red") ? kChannelBitR : 0) | (getBool(p, "green") ? kChannelBitG : 0) |
                         (getBool(p, "blue") ? kChannelBitB : 0) | (getBool(p, "alpha") ? kChannelBitA : 0);
        return invertChannels(in, mask);
    }
};

/// Ganancia y desplazamiento por canal.
class ChannelLevels final : public Operation {
public:
    std::string id() const override { return "channels.levels"; }
    std::string menu() const override { return "edit/channels"; }
    std::string label() const override { return "Gain and offset per channel"; }
    int order() const override { return 30; }
    std::vector<ParamSpec> params() const override {
        return {
            ParamSpec::real("gain_r", "Red: gain", 1.0, 0.0, 8.0, 0.05),
            ParamSpec::real("offset_r", "Red: offset (% of range)", 0.0, -100.0, 100.0, 1.0),
            ParamSpec::real("gain_g", "Green: gain", 1.0, 0.0, 8.0, 0.05),
            ParamSpec::real("offset_g", "Green: offset (% of range)", 0.0, -100.0, 100.0, 1.0),
            ParamSpec::real("gain_b", "Blue: gain", 1.0, 0.0, 8.0, 0.05),
            ParamSpec::real("offset_b", "Blue: offset (% of range)", 0.0, -100.0, 100.0, 1.0),
        };
    }
    cv::Mat apply(const cv::Mat& in, const ParamValues& p) const override {
        const std::array<double, 3> gain = {getReal(p, "gain_r"), getReal(p, "gain_g"), getReal(p, "gain_b")};
        const std::array<double, 3> offset = {getReal(p, "offset_r") / 100.0, getReal(p, "offset_g") / 100.0,
                                              getReal(p, "offset_b") / 100.0};
        return channelLevels(in, gain, offset);
    }
};

/// Reordena o sustituye canales (p. ej. intercambiar rojo y azul).
class ReorderChannels final : public Operation {
public:
    std::string id() const override { return "channels.reorder"; }
    std::string menu() const override { return "edit/channels"; }
    std::string label() const override { return "Reorder channels"; }
    int order() const override { return 40; }
    std::vector<ParamSpec> params() const override {
        const std::vector<std::string> sources = {"Red", "Green", "Blue", "Zero", "Maximum"};
        return {
            ParamSpec::choice("red_from", "Red output from", sources, 0),
            ParamSpec::choice("green_from", "Green output from", sources, 1),
            ParamSpec::choice("blue_from", "Blue output from", sources, 2),
        };
    }
    cv::Mat apply(const cv::Mat& in, const ParamValues& p) const override {
        auto source = [&](const char* key) { return static_cast<ChannelSource>(std::clamp(getInt(p, key), 0, 4)); };
        return channelReorder(in, {source("red_from"), source("green_from"), source("blue_from")});
    }
};

CVCORE_REGISTER_OPERATION(ExtractChannel)
CVCORE_REGISTER_OPERATION(InvertChannels)
CVCORE_REGISTER_OPERATION(ChannelLevels)
CVCORE_REGISTER_OPERATION(ReorderChannels)

} // namespace
