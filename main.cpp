#include <iostream>
#include <filesystem>
#include <fstream>
#include <string>
#include <regex>

namespace fs = std::filesystem;
using namespace std;

void createDummyFile(const fs::path& destPath) {
    fs::create_directories(destPath.parent_path());
    ofstream outfile(destPath, ios::binary);
    if (outfile.is_open()) {
        char dummyBytes[64] = {0};
        outfile.write(dummyBytes, 64);
        outfile.close();
    } else {
        cerr << "[ERROR] Failed to create dummy file: " << destPath << endl;
    }
}

string extractTitleID(const fs::path& appXmlPath) {
    ifstream file(appXmlPath);
    if (!file.is_open()) return "00050000_UNKNOWN";

    string line;
    regex titleIdRegex("<title_id.*?>(.*?)</title_id>");
    smatch match;

    while (getline(file, line)) {
        if (regex_search(line, match, titleIdRegex)) {
            string id = match[1].str();
            return id;
        }
    }
    return "00050000_UNKNOWN";
}

int main(int argc, char* argv[]) {
    cout << "==========================================\n";
    cout << "   Wii U Dummy Generator (SDCafiine Link) \n";
    cout << "==========================================\n\n";

    if (argc < 2) {
        cout << "USAGE: " << argv[0] << " <Path_To_Extracted_Game>\n";
        cout << "EXAMPLE: " << argv[0] << " \"C:\\Games\\Zelda_BotW\"\n";
        return 1;
    }

    fs::path sourceDir = argv[1];
    fs::path codeDir = sourceDir / "code";
    fs::path contentDir = sourceDir / "content";
    fs::path metaDir = sourceDir / "meta";

    if (!fs::exists(codeDir) || !fs::exists(contentDir) || !fs::exists(metaDir)) {
        cerr << "[ERROR] Invalid game folder! Ensure 'code', 'content', and 'meta' folders exist.\n";
        return 1;
    }

    fs::path appXml = codeDir / "app.xml";
    string titleId = extractTitleID(appXml);
    cout << "[+] Found Title ID: " << titleId << "\n";

    fs::path outSdcafiine = fs::current_path() / "Output" / "wiiu" / "sdcafiine" / titleId / "sdmode" ;
    fs::path outDummySource = fs::current_path() / "Output" / "Temp_Dummy";
    fs::path outWup = fs::current_path() / "Output" / "Dummy_WUP_Install";

    cout << "[*] Creating Directories...\n";
    fs::create_directories(outSdcafiine);
    fs::create_directories(outDummySource);
    fs::create_directories(outWup);

    cout << "[*] Copying full data for SDCafiine (this may take a while)...\n";
    try {
        fs::copy(codeDir, outSdcafiine / "code", fs::copy_options::recursive | fs::copy_options::overwrite_existing);
        fs::copy(contentDir, outSdcafiine / "content", fs::copy_options::recursive | fs::copy_options::overwrite_existing);
        cout << "[+] SDCafiine data copied successfully!\n";
    } catch (fs::filesystem_error& e) {
        cerr << "[ERROR] Cannot copy because: " << e.what() << '\n';
        return 1;
    }

    cout << "[*] Generating dummy files for WUP installation...\n";

    fs::copy(metaDir, outDummySource / "meta", fs::copy_options::recursive | fs::copy_options::overwrite_existing);
    fs::copy(codeDir, outDummySource / "code", fs::copy_options::recursive | fs::copy_options::overwrite_existing);

    for (const auto& entry : fs::recursive_directory_iterator(contentDir)) {
        if (entry.is_regular_file()) {
            fs::path relativePath = fs::relative(entry.path(), sourceDir);
            createDummyFile(outDummySource / relativePath);
        }
    }
    cout << "[+] Dummy structure ready.\n";

    cout << "[*] Running NUSPacker...\n";
    if (!fs::exists("NUSPacker.jar")) {
        cerr << "[WARNING] NUSPacker.jar not found next to the executable!\n";
        cerr << "Download it and run the command manually:\n";
        cerr << "java -jar NUSPacker.jar -in \"Output/Temp_Dummy\" -out \"Output/Dummy_WUP_Install\" -commonKey D7B00402659BA2ABD2CB0DB27FA2B656\n";
    } else {
        string command = "java -jar NUSPacker.jar -in \"Output/Temp_Dummy\" -out \"Output/Dummy_WUP_Install\" -encryptionKey 13371337133713371337133713371337 -encryptKeyWith D7B00402659BA2ABD2CB0DB27FA2B656";
        cout << "[*] NUSPacker Output:\n-----------------------------------\n";
        int result = system(command.c_str());
        cout << "-----------------------------------\n";

        if (result == 0) {
            cout << "[+] Fake WUP install package successfully built!\n";
            fs::remove_all(outDummySource);
        } else {
            cerr << "[ERROR] NUSPacker finished with an error. Read the logs above!\n";
        }
    }

    cout << "\n==========================================\n";
    cout << "DONE!\n";
    cout << "1. Copy 'wiiu' folder from Output to the root of your SD card.\n";
    cout << "2. Copy 'Dummy_WUP_Install' to your SD card 'install' folder.\n";
    cout << "3. Install via WUP Installer and launch with SDCafiine active!\n";
    cout << "==========================================\n";

    return 0;
}