#include <GL/freeglut.h> // Hoặc <GL/glut.h> tùy vào thư viện của bạn
#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <sstream>
#include <algorithm> // Thư viện để dùng hàm std::max, std::min
using namespace std;
struct Vertex { float x, y, z; };
vector<Vertex> vertices;
vector<unsigned int> vertexIndices;
float rotX = 0.0f;
float rotY = 45.0f;

void specialKeys(int key, int x, int y) {
    if (key == GLUT_KEY_RIGHT) {
        rotY += 5.0f; // Xoay phải
    }
    else if (key == GLUT_KEY_LEFT) {
        rotY -= 5.0f; // Xoay trái
    }
    else if (key == GLUT_KEY_UP) {
        rotX += 5.0f; // Xoay lên
    }
    else if (key == GLUT_KEY_DOWN) {
        rotX -= 5.0f; // Xoay xuống
    }

    // Báo cho FreeGLUT biết rằng cửa sổ cần được vẽ lại với góc mới
    glutPostRedisplay();
}
// Hàm tải và tự động chuẩn hóa file .obj
bool loadOBJ(const char* path) {
    ifstream file(path);
    if (!file.is_open()) return false;

    string line;
    while (getline(file, line)) {
        istringstream iss(line);
        string type;
        iss >> type;

        if (type == "v") {
            Vertex vertex;
            iss >> vertex.x >> vertex.y >> vertex.z;
            vertices.push_back(vertex);
        }
        else if (type == "f") {
            // Đọc mặt (Hỗ trợ cả mặt tam giác - 3 đỉnh và mặt tứ giác - 4 đỉnh)
            string vertexData;
            vector<unsigned int> tempIndices;
            while (iss >> vertexData) {
                unsigned int vIndex = stoi(vertexData.substr(0, vertexData.find('/')));
                tempIndices.push_back(vIndex - 1);
            }
            // Tự động chia các mặt lớn thành các tam giác nhỏ để OpenGL vẽ được
            for (size_t i = 1; i < tempIndices.size() - 1; ++i) {
                vertexIndices.push_back(tempIndices[0]);
                vertexIndices.push_back(tempIndices[i]);
                vertexIndices.push_back(tempIndices[i + 1]);
            }
        }
    }
    file.close();

    // =========================================================
    // THUẬT TOÁN TỰ ĐỘNG CĂN GIỮA VÀ THU GỌN MÔ HÌNH VÀO CAMERA
    // =========================================================
    if (vertices.empty()) return false;

    // Tìm giới hạn của mô hình (Bounding Box)
    float minX = vertices[0].x, maxX = vertices[0].x;
    float minY = vertices[0].y, maxY = vertices[0].y;
    float minZ = vertices[0].z, maxZ = vertices[0].z;

    for (const auto& v : vertices) {
        minX = min(minX, v.x); maxX = max(maxX, v.x);
        minY = min(minY, v.y); maxY = max(maxY, v.y);
        minZ = min(minZ, v.z); maxZ = max(maxZ, v.z);
    }

    // Tính toán tâm của mô hình và chiều dài lớn nhất
    float centerX = (minX + maxX) / 2.0f;
    float centerY = (minY + maxY) / 2.0f;
    float centerZ = (minZ + maxZ) / 2.0f;
    float maxDim = max(maxX - minX, max(maxY - minY, maxZ - minZ));

    // Dịch chuyển toàn bộ đỉnh về tâm (0,0,0) và ép kích thước tối đa là 5.0 đơn vị
    for (auto& v : vertices) {
        v.x = (v.x - centerX) / maxDim * 5.0f;
        v.y = (v.y - centerY) / maxDim * 5.0f;
        v.z = (v.z - centerZ) / maxDim * 5.0f;
    }

    return true;
}

// Hàm thiết lập góc nhìn 3D
void reshape(int w, int h) {
    if (h == 0) h = 1;
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(45.0f, (float)w / h, 0.1f, 100.0f);
    glMatrixMode(GL_MODELVIEW);
}
// Hàm vẽ một bụi cỏ
void drawGrass(float x, float y, float z) {
    glPushMatrix(); // Lưu lại vị trí hệ tọa độ hiện tại
    glTranslatef(x, y, z); // Dời cọ vẽ đến vị trí bạn muốn trồng cỏ

    glColor3f(0.2f, 0.8f, 0.2f); // Màu xanh cỏ non non
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

    glBegin(GL_TRIANGLES);
    // Lá cỏ 1 (Nghiêng sang trái)
    glVertex3f(-0.1f, 0.0f, 0.0f); // Góc gốc trái
    glVertex3f(0.1f, 0.0f, 0.0f); // Góc gốc phải
    glVertex3f(-0.3f, 0.8f, 0.0f); // Đỉnh nhọn nghiêng trái

    // Lá cỏ 2 (Đứng thẳng ở giữa)
    glVertex3f(-0.1f, 0.0f, 0.0f);
    glVertex3f(0.1f, 0.0f, 0.0f);
    glVertex3f(0.0f, 1.0f, 0.1f); // Đỉnh nhọn vươn cao

    // Lá cỏ 3 (Nghiêng sang phải)
    glVertex3f(-0.1f, 0.0f, 0.0f);
    glVertex3f(0.1f, 0.0f, 0.0f);
    glVertex3f(0.3f, 0.7f, -0.1f);
    glEnd();

    glPopMatrix(); // Trả hệ tọa độ về như cũ để không làm lệch các vật khác
}

// Hàm vẽ một cây thông
void drawTree(float x, float y, float z) {
    glPushMatrix();
    glTranslatef(x, y, z); // Dời cọ vẽ đến vị trí trồng cây

    // 1. VẼ THÂN CÂY (Dùng GL_QUADS tạo thân hình chữ nhật)
    glColor3f(0.4f, 0.2f, 0.1f); // Màu nâu gỗ
    glBegin(GL_QUADS);
    // Mặt trước của thân cây
    glVertex3f(-0.2f, 0.0f, 0.2f); // Dưới trái
    glVertex3f(0.2f, 0.0f, 0.2f); // Dưới phải
    glVertex3f(0.2f, 1.0f, 0.2f); // Trên phải
    glVertex3f(-0.2f, 1.0f, 0.2f); // Trên trái

    // Để cây có tính 3D cơ bản, vẽ thêm 1 mặt chéo chữ X
    glVertex3f(0.0f, 0.0f, -0.2f);
    glVertex3f(0.0f, 0.0f, 0.4f);
    glVertex3f(0.0f, 1.0f, 0.4f);
    glVertex3f(0.0f, 1.0f, -0.2f);
    glEnd();

    // 2. VẼ TÁN CÂY (Dùng GL_TRIANGLES tạo khối chóp 4 mặt)
    glColor3f(0.1f, 0.5f, 0.1f); // Màu xanh lá đậm
    glBegin(GL_TRIANGLES);
    // Đỉnh chóp chung cho cả 4 mặt nằm ở độ cao Y = 3.5
    // Đáy chóp nằm ở độ cao Y = 0.5 (Trùm lên thân cây một chút)

    // Mặt chóp phía trước
    glVertex3f(-1.0f, 0.5f, 1.0f);
    glVertex3f(1.0f, 0.5f, 1.0f);
    glVertex3f(0.0f, 3.5f, 0.0f);

    // Mặt chóp bên phải
    glVertex3f(1.0f, 0.5f, 1.0f);
    glVertex3f(1.0f, 0.5f, -1.0f);
    glVertex3f(0.0f, 3.5f, 0.0f);

    // Mặt chóp phía sau
    glVertex3f(1.0f, 0.5f, -1.0f);
    glVertex3f(-1.0f, 0.5f, -1.0f);
    glVertex3f(0.0f, 3.5f, 0.0f);

    // Mặt chóp bên trái
    glVertex3f(-1.0f, 0.5f, -1.0f);
    glVertex3f(-1.0f, 0.5f, 1.0f);
    glVertex3f(0.0f, 3.5f, 0.0f);
    glEnd();

    glPopMatrix();
}
// Hàm vẽ chính
void display() {
    // Nền xanh da trời nhạt
    glClearColor(0.8f, 0.9f, 1.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glLoadIdentity();

    // Đặt camera
    gluLookAt(0.0, 1.0, 10.0,
        0.0, 0.0, 0.0,
        0.0, 1.0, 0.0);

    // TẠO GÓC NHÌN ĐẸP: Xoay con sói nghiêng 45 độ để thấy rõ toàn thân
    glRotatef(rotX, 1.0f, 0.0f, 0.0f); // Rotate around X-axis
    glRotatef(rotY, 0.0f, 1.0f, 0.0f); // Rotate around Y-axis


    // ==========================================
    // VẼ MẶT PHẲNG MẶT ĐẤT (GROUND PLANE)
    // ==========================================
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glColor3f(0.4f, 0.6f, 0.4f); // Chọn màu xanh lá úa (hoặc xám tùy thích)

    glBegin(GL_QUADS); // Lệnh bắt đầu vẽ tứ giác
    // 4 đỉnh của mặt đất nằm trên mặt phẳng ngang
    // Đặt ở độ cao Y = -2.5f để chạm đúng chân con sói
    glVertex3f(-10.0f, -1.7f, -10.0f); // Góc trái - phía sau
    glVertex3f(-10.0f, -1.7f, 10.0f); // Góc trái - phía trước
    glVertex3f(10.0f, -1.7f, 10.0f); // Góc phải - phía trước
    glVertex3f(10.0f, -1.7f, -10.0f); // Góc phải - phía sau
    glEnd();


    // ... (Code vẽ mặt đất GL_QUADS cũ của bạn nằm ở đây) ...

    // Trồng một cái cây ở bên trái con sói (Tọa độ X = -4.0, độ cao chạm đất Y = -1.7)
    drawTree(-4.0f, -1.7f, -3.0f);

    // Trồng thêm một cây xa xa phía sau bên phải
    drawTree(5.0f, -1.7f, -6.0f);

    // Trồng vài bụi cỏ điểm xuyết xung quanh
    drawGrass(2.0f, -1.7f, 3.0f);
    drawGrass(-3.0f, -1.7f, 4.0f);
    drawGrass(-5.0f, -1.7f, -2.0f);

    // ==========================================
    // BƯỚC 1: TÔ ĐẶC MÔ HÌNH (Màu xám lông sói)
    // ==========================================
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL); // Dùng GL_FILL để tô đặc
    glColor3f(0.5f, 0.5f, 0.5f); // Mã màu xám

    // Bật chế độ Offset để lát nữa vẽ viền lên không bị nhấp nháy lỗi hình
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(1.0f, 1.0f);

    glBegin(GL_TRIANGLES);
    for (unsigned int i = 0; i < vertexIndices.size(); i++) {
        unsigned int index = vertexIndices[i];
        glVertex3f(vertices[index].x, vertices[index].y, vertices[index].z);
    }
    glEnd();
    glDisable(GL_POLYGON_OFFSET_FILL);

    // ==========================================
    // BƯỚC 2: VẼ LƯỚI BAO QUANH ĐỂ TẠO KHỐI (Màu đen)
    // ==========================================
    glPolygonMode(GL_FRONT_AND_BACK, GL_LINE); // Trở lại GL_LINE để vẽ viền ngoài
    glColor3f(0.1f, 0.1f, 0.1f); // Màu đen/xám đậm

    glBegin(GL_TRIANGLES);
    for (unsigned int i = 0; i < vertexIndices.size(); i++) {
        unsigned int index = vertexIndices[i];
        glVertex3f(vertices[index].x, vertices[index].y, vertices[index].z);
    }
    glEnd();

    glutSwapBuffers();
}
int main(int argc, char** argv) {
    glutInit(&argc, argv);
    // Sử dụng GLUT_DOUBLE để tránh hiện tượng nhấp nháy màn hình
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(800, 600);
    glutCreateWindow("Mo Hinh Con Soi 3D");

    // LƯU Ý: THAY ĐỔI TÊN FILE OBJ CỦA BẠN TẠI ĐÂY
    if (!loadOBJ("Wolf_One_obj.obj")) {
        cout << "Loi: Khong the tai file OBJ. Vui long kiem tra lai ten file!\n";
        system("pause"); // Dừng màn hình để đọc lỗi
        return -1;
    }

    // Bật chế độ kiểm tra chiều sâu để các mặt 3D không đè nhau
    glEnable(GL_DEPTH_TEST);

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutSpecialFunc(specialKeys);
    glutMainLoop();
    return 0;
}