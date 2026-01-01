#include <iostream>
#include <filesystem>
#include <fstream>
#include <string>
#include <zlib.h> // headee for the zlib compression library
#include <vector>
#include <iterator>
#include <sstream>
#include <ctime>
#include <openssl/sha.h> // header for SHA1 hashing

using namespace std;


void ensureDir(const string& path) {
    filesystem::create_directory(path);
}


string sha1_hex(const vector<unsigned char>& data) {
    unsigned char hash[SHA_DIGEST_LENGTH];
    SHA1(data.data(), data.size(), hash);
    char hexHash[41];
    for (int i = 0; i < 20; i++)
        sprintf(hexHash + i * 2, "%02x", hash[i]);
    hexHash[40] = '\0';
    return string(hexHash);
}

// helper function: compress data with zlib
vector<unsigned char> compress_data(const vector<unsigned char>& data) {
    uLongf compressedSize = compressBound(data.size());
    vector<unsigned char> compressed(compressedSize);
    compress(compressed.data(), &compressedSize, data.data(), data.size());
    compressed.resize(compressedSize);
    return compressed;
}

int main(int argc, char *argv[])
{
    cout << unitbuf;
    cerr << unitbuf;

    cerr << "Logs from your program will appear here!\n";

    if (argc < 2) {
        cerr << "No command provided.\n";
        return EXIT_FAILURE;
    }

    string command = argv[1];

   
    // INIT COMMAND
  
    if (command == "init") {
        try {
            ensureDir(".git");
            ensureDir(".git/objects");
            ensureDir(".git/refs");

            ofstream headFile(".git/HEAD");
            headFile << "ref: refs/heads/main\n";

            cout << "Initialized git directory\n";
        } catch (const filesystem::filesystem_error& e) {
            cerr << e.what() << '\n';
            return EXIT_FAILURE;
        }
    }

    // CAT-FILE COMMAND
  
    else if (command == "cat-file") {
        if (argc != 4 || string(argv[2]) != "-p") {
            cerr << "Usage: cat-file -p <hash>\n";
            return EXIT_FAILURE;
        }

        string hash = argv[3];
        string dirName = hash.substr(0, 2);
        string fileName = hash.substr(2);
        string path = ".git/objects/" + dirName + "/" + fileName;

        ifstream file(path, ios::binary);
        if (!file) {
            cerr << "Error: Could not open file " << path << '\n';
            return EXIT_FAILURE;
        }

        // read compressed object
        vector<char> compressedData((istreambuf_iterator<char>(file)), istreambuf_iterator<char>());
        file.close();

        vector<char> decompressedData(1024 * 1024);
        z_stream strm{};
        strm.next_in = reinterpret_cast<Bytef*>(compressedData.data());
        strm.avail_in = compressedData.size();
        strm.next_out = reinterpret_cast<Bytef*>(decompressedData.data());
        strm.avail_out = decompressedData.size();

        if (inflateInit(&strm) != Z_OK) {
            cerr << "Error: inflateInit failed\n";
            return EXIT_FAILURE;
        }

        int result = inflate(&strm, Z_FINISH);
        if (result != Z_STREAM_END) {
            cerr << "Error: Failed to decompress data\n";
            inflateEnd(&strm);
            return EXIT_FAILURE;
        }

        inflateEnd(&strm);

        
        char* data = decompressedData.data();
        size_t i = 0;
        while (i < strm.total_out && data[i] != '\0') i++;
        i++;

        cout.write(data + i, strm.total_out - i);
    }

    
    // HASH-OBJECT COMMAND
  
    else if (command == "hash-object") {
        if (argc != 4 || string(argv[2]) != "-w") {
            cerr << "Usage: hash-object -w <file>\n";
            return EXIT_FAILURE;
        }

        string filename = argv[3];
        ifstream file(filename, ios::binary);
        if (!file) {
            cerr << "Error: Could not open file\n";
            return EXIT_FAILURE;
        }

        vector<char> content((istreambuf_iterator<char>(file)), istreambuf_iterator<char>());
        file.close();

        // blob header: "blob <size>\0"
        string header = "blob " + to_string(content.size()) + '\0';

        vector<unsigned char> fullData;
        fullData.insert(fullData.end(), header.begin(), header.end());
        fullData.insert(fullData.end(), content.begin(), content.end());

        string hashStr = sha1_hex(fullData);

        string dirName = hashStr.substr(0, 2);
        string fileName = hashStr.substr(2);
        string dirPath = ".git/objects/" + dirName;
        string filePath = dirPath + "/" + fileName;

        ensureDir(".git");
        ensureDir(".git/objects");
        ensureDir(dirPath);

        vector<unsigned char> compressed = compress_data(fullData);

        ofstream out(filePath, ios::binary);
        out.write(reinterpret_cast<char*>(compressed.data()), compressed.size());
        out.close();

        cout << hashStr << '\n';
    }

    // WRITE-TREE COMMAND
        else if (command == "write-tree") {
        // simple: write a single tree from current directory (only files, no subdirs)
        vector<char> treeData;
        for (const auto& entry : filesystem::directory_iterator(".")) {
            if (!entry.is_regular_file()) continue;
            string name = entry.path().filename().string();
            if (name == "your_program.exe") continue;
            if (name == "main.cpp") continue;

            // get blob hash
            string cmd = "hash-object -w " + name;
           
            ifstream file(name, ios::binary);
            vector<char> content((istreambuf_iterator<char>(file)), istreambuf_iterator<char>());
            file.close();

            string header = "blob " + to_string(content.size()) + '\0';
            vector<unsigned char> fullData;
            fullData.insert(fullData.end(), header.begin(), header.end());
            fullData.insert(fullData.end(), content.begin(), content.end());
            string hash = sha1_hex(fullData);

            // tree entry: 100644 <name>\0<hash bytes>
            string entryStr = "100644 " + name + '\0';
            treeData.insert(treeData.end(), entryStr.begin(), entryStr.end());
            for (int i = 0; i < 20; i++) {
                treeData.push_back((unsigned char)stoi(hash.substr(i * 2, 2), nullptr, 16));
            }
        }

        string header = "tree " + to_string(treeData.size()) + '\0';
        vector<unsigned char> fullData;
        fullData.insert(fullData.end(), header.begin(), header.end());
        fullData.insert(fullData.end(), treeData.begin(), treeData.end());

        string treeHash = sha1_hex(fullData);

        string dirName = treeHash.substr(0, 2);
        string fileName = treeHash.substr(2);
        string dirPath = ".git/objects/" + dirName;
        string filePath = dirPath + "/" + fileName;

        ensureDir(dirPath);
        vector<unsigned char> compressed = compress_data(fullData);
        ofstream out(filePath, ios::binary);
        out.write(reinterpret_cast<char*>(compressed.data()), compressed.size());
        out.close();

        cout << treeHash << '\n';
    }

    
    // LS-TREE COMMAND
   
    else if (command == "ls-tree") {
        if (argc != 3) {
            cerr << "Usage: ls-tree <tree-hash>\n";
            return EXIT_FAILURE;
        }
        string hash = argv[2];
        string dirName = hash.substr(0, 2);
        string fileName = hash.substr(2);
        string path = ".git/objects/" + dirName + "/" + fileName;

        ifstream file(path, ios::binary);
        vector<char> compressedData((istreambuf_iterator<char>(file)), istreambuf_iterator<char>());
        file.close();

        vector<char> decompressedData(1024 * 1024);
        z_stream strm{};
        strm.next_in = reinterpret_cast<Bytef*>(compressedData.data());
        strm.avail_in = compressedData.size();
        strm.next_out = reinterpret_cast<Bytef*>(decompressedData.data());
        strm.avail_out = decompressedData.size();

        inflateInit(&strm);
        inflate(&strm, Z_FINISH);
        inflateEnd(&strm);

        char* data = decompressedData.data();
        size_t i = 0;
        while (i < strm.total_out && data[i] != '\0') i++;
        i++;

        // for simplicity: print raw tree bytes
        cout.write(data + i, strm.total_out - i);
    }

    // COMMIT-TREE COMMAND

    else if (command == "commit-tree") {
        if (argc != 4) {
            cerr << "Usage: commit-tree <tree-hash> <message>\n";
            return EXIT_FAILURE;
        }
        string treeHash = argv[2];
        string message = argv[3];

        string content = "tree " + treeHash + "\n";
        content += "author Example <example@example.com> 0 +0000\n";
        content += "committer Example <example@example.com> 0 +0000\n\n";
        content += message + "\n";

        string header = "commit " + to_string(content.size()) + '\0';
        vector<unsigned char> fullData(header.begin(), header.end());
        fullData.insert(fullData.end(), content.begin(), content.end());

        string hash = sha1_hex(fullData);

        string dirName = hash.substr(0, 2);
        string fileName = hash.substr(2);
        string dirPath = ".git/objects/" + dirName;
        string filePath = dirPath + "/" + fileName;

        ensureDir(dirPath);
        vector<unsigned char> compressed = compress_data(fullData);
        ofstream out(filePath, ios::binary);
        out.write(reinterpret_cast<char*>(compressed.data()), compressed.size());
        out.close();

        cout << hash << '\n';
    }

   
    // LOG COMMAND
    -
    else if (command == "log") {
        cerr << "Simple log is not implemented in detail yet\n";
    }

    else {
        cerr << "Unknown command " << command << '\n';
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
