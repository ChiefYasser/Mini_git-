#include <iostream>
#include <filesystem>
#include <fstream>
#include <string>
#include <zlib.h> // Header for the zlib compression library
#include <vector>
#include <iterator>

using namespace std;
using namespace ztr ; 

int main(int argc, char *argv[])
{

    // Flush after every std::cout / std::cerr
    cout << unitbuf;
    cerr << unitbuf;
    // You can use print statements as follows for debugging, they'll be visible when running tests.

    cerr << "Logs from your program will appear here!\n";

    if (argc < 2) {
        cerr << "No command provided.\n";
        return EXIT_FAILURE;
    }

    string command = argv[1];

    if (command == "init") {

        try {
            filesystem::create_directory(".git");
            filesystem::create_directory(".git/objects");
            filesystem::create_directory(".git/refs");

            ofstream headFile(".git/HEAD");
            headFile << "ref: refs/heads/main\n";

            cout << "Initialized git directory\n";
        }
        catch (const filesystem::filesystem_error& e) {
            cerr << e.what() << '\n';
            return EXIT_FAILURE;
        }

    }
    else if (command == "cat-file") {
    
        if (argc != 4 || string(argv[2]) != "-p") {
        cerr << "Usage: cat-file -p <hash>\n";
        return EXIT_FAILURE;
    }
      string hash = argv[3];      
      string format = argv[2];   
      string dirName = hash.substr(0, 2);  // the first two caracters of the hash has a role pf the id of the directory 
      string fileName = hash.substr(2);   // the res t of the hash 

     string path = ".git/objects/" + dirName + "/" + fileName; 

    // now we going to  open the file but in binary mode so thats why we use ios :: binary 
     ifstream file (path, ios::binary);
     if (!file) {
        cerr << "Error: Could not open file " << path << '\n';
        return EXIT_FAILURE;
     }

     // now we read the compressed data file 
     // so we going to read raw date from the file so we gon use ifstream::read
        vector<char> compressedData((istreambuf_iterator<char>(file)), istreambuf_iterator<char>());
        file.close();

        // Decompress the data using zlib
        vector<char> decompressedData;
        uLong decompressedSize = 0;
        int result = uncompress((Bytef*)decompressedData.data(), &decompressedSize, (const Bytef*)compressedData.data(), compressedData.size());
        if (result != Z_OK) {
            cerr << "Error: Failed to decompress data\n";
            return EXIT_FAILURE;
        }

        // Output the decompressed data
        cout.write(decompressedData.data(), decompressedSize);

    }
    else {
        cerr << "Unknown command " << command << '\n';
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
