#pragma once

namespace Dhaka::Ui
{
// Tools/interface.swift draws six columns of 64 pt icons above three columns
// of 128 x 32 pt Bangla captions. Both share the same tile order through Meal.
inline constexpr int InterfaceAtlas = -5;
enum class Icon
{
    Map, Messages, Wallet, Bus, Work, Market,
    Calendar, Camera, Contacts, Home, Bag, Settings,
    Phone, Keys, Shirt, Pin, Tea, Meal,
    Gift, Book, Groceries, Clock, Save, Flower
};
} // namespace Dhaka::Ui
