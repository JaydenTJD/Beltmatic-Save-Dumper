#include <iostream>
#include <filesystem>
#include <string>
#include <vector>
#include <fstream>
#include <iomanip>
#include "./CubbyMenu.hpp"
#include "./zip_file.hpp"

std::vector<int> key = {
    0x07, 0xd7, 0xa9, 0x0b, 0x3e, 0x38, 0x8b, 0x28,
    0x80, 0xc4, 0x1d, 0x24, 0x56, 0x0c, 0xf4, 0x74,
    0xaf, 0x53, 0x39, 0x8e, 0x03, 0xff, 0xf9, 0x4b,
    0xd0, 0x8f, 0x2c, 0x3e, 0xa5, 0x5c, 0xd8, 0x40,
    0x18, 0x01, 0x7d, 0x14, 0x52, 0x6b, 0x2b, 0x0b,
    0x7b, 0x79, 0x1f, 0x63, 0xfa, 0xfc, 0x0f, 0xd6,
    0x5a, 0xea, 0x60, 0x70, 0xa3, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};

std::vector<std::string> get_save_names(const std::string& path) {
    std::vector<std::string> files;
    for (const auto& entry : std::filesystem::directory_iterator(path)) {
        if (entry.is_regular_file() && entry.path().extension() == ".sav") {
            files.push_back(entry.path().stem().string());
        }
    }
    return(files);
}

void extract(std::string path, std::string name) {
    std::cout << "Extracting " + name + ".sav" << std::endl;
    std::string fullpath = path + name + ".sav";
    std::cout << "Full File Path: " + fullpath << std::endl;
    std::ifstream infile(fullpath, std::ios::binary | std::ios::ate);
    std::streamsize size = infile.tellg();
    infile.seekg(0, std::ios::beg);
    std::vector<unsigned char> buffer(size);
    if (!infile.read(reinterpret_cast<char*>(buffer.data()), size)) return;
    std::vector<unsigned char> XOR;
    XOR.reserve(size);
    for (size_t i = 0; i < buffer.size(); ++i) {
        unsigned char decrypted_byte = buffer[i] ^ key[(i + buffer.size()) % 53];
        XOR.push_back(decrypted_byte);
    }
    std::filesystem::create_directory(name);
    miniz_cpp::zip_file archive(XOR);
    archive.extractall(name);
    std::cout << "Succesfully extracted to " + name + "/savegame.xml" << std::endl;
}

void all(std::string game, std::string path) {
    if (game == "Both") {
        for (std::string& save : get_save_names(path + "\\Beltmatic\\Saves\\")) {
            extract(path + "\\Beltmatic\\Saves\\", save);
        }
        for (std::string& save : get_save_names(path + "\\Beltex\\Saves\\")) {
            extract(path + "\\Beltex\\Saves\\", save);
        }
    } else {
        for (std::string& save : get_save_names(path)) {
            extract(path, save);
        }
    }
}

int main() {
    std::string game;
    CubbyMenu::Menu gameselect;
    gameselect.add_header("Enter the number corrosponding to the game:");
    gameselect.add_item("Both", [&game](){game = "Both";});
    gameselect.add_item("Beltmatic", [&game](){game = "\\Beltmatic\\Saves\\";});
    gameselect.add_item("Beltex", [&game](){game = "\\Beltex\\Saves\\";});
    gameselect.print();

    std::string path = std::getenv("APPDATA");
    CubbyMenu::Menu menu;
    if (game == "Both") {
        std::cout << "Saves will be listed in alphabetical order separated by the game. Beltmatic first then Beltex." << std::endl;
    }
    menu.add_header("Enter the number corrosponding to the save:");
    menu.add_item("All", [game, &path](){all(game, path);});

    if (game == "Both") {
        std::vector<std::string> saves = get_save_names(path + "\\Beltmatic\\Saves\\");
        std::vector<std::string> xsaves = get_save_names(path + "\\Beltex\\Saves\\");
        for (std::string& save : saves) {
            menu.add_item(save, [path, save](){extract(path + "\\Beltmatic\\Saves\\", save);});
        }
        for (std::string& save : xsaves) {
            menu.add_item(save, [path, save](){extract(path + "\\Beltex\\Saves\\", save);});
        }
        menu.print();
    } else {
        path += game;
        std::vector<std::string> saves = get_save_names(path);
        for (std::string& save : saves) {
            menu.add_item(save, [path, save](){extract(path, save);});
        }
        menu.print();
    }
    
    
    return EXIT_SUCCESS;
}