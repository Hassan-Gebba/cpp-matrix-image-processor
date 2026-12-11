#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"
#include <iostream>
#include <vector>
#include <string>
#include <cmath>
#include <algorithm>
#include <cstdlib>
using namespace std; 
using Mat = vector<vector<double>>;

string cleanPath(string s) {
    while (!s.empty() && (s.front()=='"' || s.front()=='\'' || s.front()=='&' || s.front()==' ')) s.erase(s.begin());
    while (!s.empty() && (s.back()=='"' || s.back()=='\'' || s.back()=='\r' || s.back()=='\n' || s.back()==' ')) s.pop_back();
    return s;
}

vector<double> gaussJordan(Mat A, vector<double> b) {
    int n = b.size();
    for (int i = 0; i < n; i++) {
        int p = i; for (int k = i + 1; k < n; k++) if (fabs(A[k][i]) > fabs(A[p][i])) p = k;
        swap(A[i], A[p]); swap(b[i], b[p]);
        for (int k = 0; k < n; k++) if (k != i) {
            double f = A[k][i] / A[i][i];
            for (int j = 0; j < n; j++) A[k][j] -= f * A[i][j];
            b[k] -= f * b[i];
        }
    }
    for (int i = 0; i < n; i++) b[i] /= A[i][i]; return b;
}

void saveShow(const vector<unsigned char>& v, int w, int h, const string& path) {
    if (!stbi_write_png(path.c_str(), w, h, 3, v.data(), w * 3)) { cout << "Save failed!\n"; return; }
    cout << "[Saved] " << path << "\n";
#ifdef _WIN32
    system(("start \"\" \"" + path + "\"").c_str());
#elif __APPLE__
    system(("open \"" + path + "\"").c_str());
#else
    system(("xdg-open \"" + path + "\"").c_str());
#endif
}

int main() {
    int w, h, n; unsigned char* raw = nullptr; string path;
    cout << "Drag image file here + Enter:\n> ";
    getline(cin, path); path = cleanPath(path);
    
    raw = stbi_load(path.c_str(), &w, &h, &n, 3);
    if (!raw) { cout << "[ERROR] Cannot open image.\n"; return 1; }
    cout << "[OK] Loaded " << w << "x" << h << "\n";

    // Gets the exact folder of your image so CMD saves it there, not in System32!
    string outDir = "";
    size_t slash = path.find_last_of("/\\");
    if (slash != string::npos) outDir = path.substr(0, slash + 1);

    vector<unsigned char> img(raw, raw + w * h * 3); stbi_image_free(raw);
    saveShow(img, w, h, outDir + "original.png"); // Show BEFORE
    
    vector<double> w3 = gaussJordan({{2,1,0},{1,3,1},{0,1,2}}, {1.185, 2.174, 0.815});
    int choice = 0;
    
    while (true) {
        cout << "\n1.Grayscale 2.Brightness 3.Flip 4.B&W 5.Exit\nChoose: ";
        cin >> choice; if (choice == 5) break;
        
        vector<unsigned char> out(w*h*3); string outName;
        for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
            int i = (y * w + x) * 3, j = (y * w + (w - 1 - x)) * 3;
            unsigned char g = (unsigned char)(w3[0]*img[i] + w3[1]*img[i+1] + w3[2]*img[i+2]);
            if (choice == 1) { out[i]=out[i+1]=out[i+2]=g; outName="grayscale.png"; }
            else if (choice == 2) { for (int c=0;c<3;c++){int v=img[i+c]+50; out[i+c]=(unsigned char)(v>255?255:v);} outName="bright.png"; }
            else if (choice == 3) { out[j]=img[i]; out[j+1]=img[i+1]; out[j+2]=img[i+2]; outName="flip.png"; }
            else if (choice == 4) { out[i]=out[i+1]=out[i+2]=(g>127?255:0); outName="bw.png"; }
        }
        saveShow(out, w, h, outDir + outName); // Show AFTER
    }
    return 0;
}