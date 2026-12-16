#include <stdlib.h>
#include <vector>
#include <cmath>

#include "GL\freeglut.h"
#include <glm/glm.hpp>

struct DgLine {
	glm::vec3 p{ 0.0f, 0.0f, 0.0f };
	glm::vec3 v{ 0.0f, 0.0f, 1.0f };
	DgLine() = default;
	DgLine(const glm::vec3& _p, const glm::vec3& _v) : p(_p), v(glm::normalize(_v)) {}
	glm::vec3 Eval(float t) const { return p + t * v; }
};

struct DgSphere {
	glm::vec3 Pos{ 0.0f, 0.0f, 0.0f };
	float Rad = 0.0f;
	glm::vec3 Kd{ 0.0f }, Ks{ 0.0f };
	float ns = 0.0f;
	bool bTransparent = false;
};

struct DgLight {
	glm::vec3 Pos{ 0.0f, 0.0f, 0.0f };
	glm::vec3 I{ 0.0f };
};

struct DgPlane {
	glm::vec3 n{ 0.0f, 1.0f, 0.0f };
	float d = 0.0f;
	glm::vec3 Kd{ 0.0f }, Ks{ 0.0f };
	float ns = 0.0f;
};

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#define MAX_DEPTH 2
#define H 768
#define W 1024
unsigned char Image[H * W * 3];

bool bShadow = true;
int ManipulateMode = 0;
int StartPt[2];
float Axis[3] = { 1.0f, 0.0f, 0.0f };
float Angle = 0.0f;
float RotMat[16] = { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 };
float Zoom = -30.0f;
float Pan[3] = { 0.0f, 0.0f, 0.0f };

std::vector<DgSphere> SphereList;
std::vector<DgLight>  LightList;
std::vector<DgPlane>  PlaneList;

void Render();
void Reshape(int w, int h);
void Timer(int id);
void Mouse(int button, int state, int x, int y);
void Motion(int x, int y);
void MouseWheel(int button, int dir, int x, int y);
void Keyboard(unsigned char key, int x, int y);

void CreateImage();
glm::vec3 RayTrace(glm::vec3 orig, DgLine ray, int depth);
glm::vec3 Phong(glm::vec3 O, glm::vec3 P, glm::vec3 N, glm::vec3 Kd, glm::vec3 Ks, float Ns);
bool intersect_line_sphere_all(DgLine ray, int& sidx, float& t);
bool intersect_line_plane_all(DgLine ray, int& pidx, float& t);
glm::vec3 intersect_line_sphere(DgLine ray, DgSphere s);

void InitScene();
void GetSphereCoord(int x, int y, float* px, float* py, float* pz);
void GetViewTransform(glm::vec3& orig, glm::vec3& x_axis, glm::vec3& y_axis, glm::vec3& z_axis);

int main(int argc, char** argv)
{
	glutInit(&argc, argv);
	glutInitWindowSize(W, H);
	glutInitDisplayMode(GLUT_RGBA | GLUT_DEPTH | GLUT_DOUBLE);
	glutCreateWindow("RayTracer");
	InitScene();
	glutDisplayFunc(Render);
	glutReshapeFunc(Reshape);
	glutMouseFunc(Mouse);
	glutMotionFunc(Motion);
	glutMouseWheelFunc(MouseWheel);
	glutKeyboardFunc(Keyboard);
	glutTimerFunc(20, Timer, 0);
	glutMainLoop();
	return 0;
}

void InitScene()
{
	DgLight Light0;
	Light0.Pos = glm::vec3(30.0f, 30.0f, 100.0f);
	Light0.I = glm::vec3(1.0f, 1.0f, 1.0f);
	LightList.push_back(Light0);

	DgSphere Sphere0;
	Sphere0.Pos = glm::vec3(0.0f, 0.0f, 5.0f);
	Sphere0.Rad = 3.0f;
	Sphere0.Kd = glm::vec3(0.8f, 0.8f, 0.8f);
	Sphere0.Ks = glm::vec3(0.7f, 0.7f, 0.7f);
	Sphere0.ns = 64.0f;
	Sphere0.bTransparent = true;
	SphereList.push_back(Sphere0);

	DgSphere Sphere1;
	Sphere1.Pos = glm::vec3(-4.0f, 4.0f, 0.0f);
	Sphere1.Rad = 3.0f;
	Sphere1.Kd = glm::vec3(0.7f, 0.0f, 0.0f);
	Sphere1.Ks = glm::vec3(0.7f, 0.7f, 0.7f);
	Sphere1.ns = 64.0f;
	SphereList.push_back(Sphere1);

	DgSphere Sphere2;
	Sphere2.Pos = glm::vec3(-4.0f, -4.0f, 0.0f);
	Sphere2.Rad = 3.0f;
	Sphere2.Kd = glm::vec3(0.0f, 0.7f, 0.0f);
	Sphere2.Ks = glm::vec3(0.7f, 0.7f, 0.7f);
	Sphere2.ns = 64.0f;
	SphereList.push_back(Sphere2);

	DgSphere Sphere3;
	Sphere3.Pos = glm::vec3(4.0f, -4.0f, 0.0f);
	Sphere3.Rad = 3.0f;
	Sphere3.Kd = glm::vec3(0.0f, 0.0f, 0.7f);
	Sphere3.Ks = glm::vec3(0.7f, 0.7f, 0.7f);
	Sphere3.ns = 64.0f;
	SphereList.push_back(Sphere3);

	DgSphere Sphere4;
	Sphere4.Pos = glm::vec3(4.0f, 4.0f, 0.0f);
	Sphere4.Rad = 3.0f;
	Sphere4.Kd = glm::vec3(0.0f, 0.7f, 0.7f);
	Sphere4.Ks = glm::vec3(0.7f, 0.7f, 0.7f);
	Sphere4.ns = 64.0f;
	SphereList.push_back(Sphere4);

	// xz plane (y = -10, floor): n=(0,1,0), d=10  →  y=-10
	DgPlane Plane1;
	Plane1.n = glm::vec3(0.0f, 1.0f, 0.0f);
	Plane1.d = 10.0f;
	Plane1.Kd = glm::vec3(0.9f, 0.9f, 0.9f);
	Plane1.Ks = glm::vec3(0.9f, 0.9f, 0.9f);
	Plane1.ns = 64.0f;
	PlaneList.push_back(Plane1);
}

void Reshape(int w, int h)
{
	glViewport(0, 0, w, h);
}

void Render()
{
	glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	CreateImage();
	glDrawPixels(W, H, GL_RGB, GL_UNSIGNED_BYTE, Image);
	glutSwapBuffers();
	glutPostRedisplay();
}

void Timer(int id)
{
	static double theta = 0.0;
	theta += 0.1;
	SphereList[0].Pos[0] = (float)(2.0 * cos(theta));
	SphereList[0].Pos[1] = (float)(2.0 * sin(theta));
	glutTimerFunc(30, Timer, 0);
}

void Mouse(int button, int state, int x, int y)
{
	if (state == GLUT_DOWN)
	{
		StartPt[0] = x;
		StartPt[1] = y;
		if (button == GLUT_LEFT_BUTTON)
			ManipulateMode = 1;
		if (button == GLUT_RIGHT_BUTTON)
			ManipulateMode = 2;
	}
	if (state == GLUT_UP)
	{
		ManipulateMode = 0;
		StartPt[0] = StartPt[1] = 0;
		Angle = 0.0f;
	}
}

void Motion(int x, int y)
{
	if (ManipulateMode == 1)
	{
		float px, py, pz, qx, qy, qz;
		GetSphereCoord(StartPt[0], StartPt[1], &px, &py, &pz);
		GetSphereCoord(x, y, &qx, &qy, &qz);
		Axis[0] = py * qz - pz * qy;
		Axis[1] = pz * qx - px * qz;
		Axis[2] = px * qy - py * qx;
		Angle = 0.0f;
		float len = Axis[0] * Axis[0] + Axis[1] * Axis[1] + Axis[2] * Axis[2];
		if (len > 0.000001f)
			Angle = acosf(px * qx + py * qy + pz * qz) * 180.0f / 3.141592f;
	}
	if (ManipulateMode == 2)
	{
		float dx = (float)(x - StartPt[0]) * 0.01f;
		float dy = (float)(StartPt[1] - y) * 0.01f;
		Pan[0] += RotMat[0] * dx + RotMat[1] * dy;
		Pan[1] += RotMat[4] * dx + RotMat[5] * dy;
		Pan[2] += RotMat[8] * dx + RotMat[9] * dy;
	}
	StartPt[0] = x;
	StartPt[1] = y;
}

void MouseWheel(int button, int dir, int x, int y)
{
	if (dir > 0) Zoom += 1.0f;
	else         Zoom -= 1.0f;
}

void Keyboard(unsigned char key, int x, int y)
{
	if (key == 's' || key == 'S')
		bShadow = !bShadow;
}

void GetSphereCoord(int x, int y, float* px, float* py, float* pz)
{
	*px = (2.0f * x - W) / W;
	*py = (-2.0f * y + H) / H;
	float r = (*px) * (*px) + (*py) * (*py);
	if (r >= 1.0f)
	{
		*px = *px / sqrtf(r);
		*py = *py / sqrtf(r);
		*pz = 0.0f;
	}
	else
		*pz = sqrtf(1.0f - r);
}

void GetViewTransform(glm::vec3& orig, glm::vec3& x_axis, glm::vec3& y_axis, glm::vec3& z_axis)
{
	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();
	glTranslatef(0.0f, 0.0f, Zoom);
	glRotatef(Angle, Axis[0], Axis[1], Axis[2]);
	glMultMatrixf(RotMat);
	glGetFloatv(GL_MODELVIEW_MATRIX, RotMat);
	RotMat[12] = RotMat[13] = RotMat[14] = 0.0f;
	glTranslatef(Pan[0], Pan[1], Pan[2]);
	float MV[16];
	glGetFloatv(GL_MODELVIEW_MATRIX, MV);
	orig = glm::vec3(-(MV[0] * MV[12] + MV[1] * MV[13] + MV[2] * MV[14]),
		-(MV[4] * MV[12] + MV[5] * MV[13] + MV[6] * MV[14]),
		-(MV[8] * MV[12] + MV[9] * MV[13] + MV[10] * MV[14]));
	x_axis = glm::normalize(glm::vec3(MV[0], MV[4], MV[8]));
	y_axis = glm::normalize(glm::vec3(MV[1], MV[5], MV[9]));
	z_axis = glm::normalize(glm::vec3(MV[2], MV[6], MV[10]));
}

void CreateImage()
{
	glm::vec3 orig, x_axis, y_axis, z_axis;
	GetViewTransform(orig, x_axis, y_axis, z_axis);
	static float h = (float)tan(M_PI * 15.0 / 180.0);
	static float w = h * 4.0f / 3.0f;

#pragma omp parallel for
	for (int i = 0; i < H; ++i)
	{
		for (int j = 0; j < W; ++j)
		{
			float x = -w + 2.0f * w * (float)j / (W - 1);
			float y = h - 2.0f * h * (float)i / (H - 1);
			float z = -1.0f;
			glm::vec3 p = orig + x * x_axis + y * y_axis + z * z_axis;
			DgLine ray(orig, p - orig);
			glm::vec3 Color = RayTrace(orig, ray, 0);

			int idx = ((H - 1 - i) * W + j) * 3;
			Image[idx] = (Color[0] > 1.0f) ? 255 : (unsigned char)(Color[0] * 255);
			Image[idx + 1] = (Color[1] > 1.0f) ? 255 : (unsigned char)(Color[1] * 255);
			Image[idx + 2] = (Color[2] > 1.0f) ? 255 : (unsigned char)(Color[2] * 255);
		}
	}
}

glm::vec3 RayTrace(glm::vec3 orig, DgLine ray, int depth)
{
	glm::vec3 C(0.0f);
	if (depth == MAX_DEPTH)
		return C;
	depth++;

	int   sidx;  float t_s = FLT_MAX;
	int   pidx;  float t_p = FLT_MAX;
	bool hit_s = intersect_line_sphere_all(ray, sidx, t_s);
	bool hit_p = intersect_line_plane_all(ray, pidx, t_p);

	if (!hit_s && !hit_p)
		return C;

	if (hit_s && (!hit_p || t_s <= t_p))
	{
		// --- sphere hit ---
		glm::vec3 P = ray.Eval(t_s);
		glm::vec3 N = glm::normalize(P - SphereList[sidx].Pos);
		glm::vec3 V = ray.v;
		glm::vec3 R = V - 2.0f * glm::dot(N, V) * N;
		DgLine ray_reflect(P, R);

		glm::vec3 Kd = SphereList[sidx].Kd;
		glm::vec3 Ks = SphereList[sidx].Ks;
		float     Ns = SphereList[sidx].ns;

		if (SphereList[sidx].bTransparent)
		{
			float eta1 = 1.00f;
			float eta2 = 1.025f;
			float cs1 = glm::dot(N, -V);
			float cs2 = sqrtf(1.0f - (eta1 / eta2) * (eta1 / eta2) * (1.0f - cs1 * cs1));
			glm::vec3 T = glm::normalize((eta1 / eta2) * V - (cs2 - (eta1 / eta2) * cs1) * N);
			DgLine inner_ray(P, T);

			glm::vec3 P1 = intersect_line_sphere(inner_ray, SphereList[sidx]);
			glm::vec3 V1 = inner_ray.v;
			glm::vec3 N1 = glm::normalize(SphereList[sidx].Pos - P1);
			cs1 = glm::dot(N1, -V1);
			cs2 = sqrtf(1.0f - (eta2 / eta1) * (eta2 / eta1) * (1.0f - cs1 * cs1));
			glm::vec3 T1 = glm::normalize((eta2 / eta1) * V1 - (cs2 - (eta2 / eta1) * cs1) * N1);
			DgLine ray_refract(P1, T1);

			C = Phong(orig, P, N, Kd, Ks, Ns) + 0.3f * RayTrace(orig, ray_reflect, depth) + 0.3f * RayTrace(orig, ray_refract, depth);
		}
		else
		{
			C = Phong(orig, P, N, Kd, Ks, Ns) + 0.5f * RayTrace(orig, ray_reflect, depth);
		}
	}
	else
	{
		// --- plane hit ---
		glm::vec3 P = ray.Eval(t_p);
		glm::vec3 N = PlaneList[pidx].n;
		if (glm::dot(N, ray.v) > 0) N = -N;

		glm::vec3 V = ray.v;
		glm::vec3 R = V - 2.0f * glm::dot(N, V) * N;
		C = Phong(orig, P, N, PlaneList[pidx].Kd, PlaneList[pidx].Ks, PlaneList[pidx].ns) + 0.5f * RayTrace(P, DgLine(P, R), depth);
	}

	return C;
}

/*!
 *	\brief 장면 속 가장 가까운 교차구 계산
 *  
 *	\param[in]	ray		광선
 *	\param[out]	sidx	가장 가까운 교차구의 인덱스가 저장됨
 * 	\param[out]	t		교차 시간이 저장됨
 * 
 *	\return	광선이 장면속 구와 교차하면 true, 아니면 false를 반환
 */
bool intersect_line_sphere_all(DgLine ray, int& sidx, float& t)
{	
	// 자기 자신과 부딪히거나 연산오류를 방지하기 위해 선언. 
	float EPSILON = 1.0e-4f;
	// 가장 가까운 인덱스 -> -1로 초기화.  
	sidx = -1;
	t = FLT_MAX;

	// 모든 구에 대해 검사한다. 
	for (int i = 0; i < (int)SphereList.size(); ++i)
	{
		const DgSphere& s = SphereList[i];

		// 광선 시작점에서 구 중심까지의 벡터. 
		glm::vec3 u = ray.p - s.Pos;
		
		// 직선의 방정식과 구의 방정식을 이용하여 교점 여부를 계산한다. 
		float b = 2.0f * glm::dot(u, ray.v);
		float c = glm::dot(u, u) - s.Rad * s.Rad;
		float det = b * b - 4.0f * c;

		// 판별식이 0보다 작으면 교차하지 않는다. 
		if (det < 0.0f)
			continue;

		// 각 점들을 계산한다. t0이 제일 처음 만나는 교점이다. 
		float sqrt_det = sqrtf(det);
		float t0 = (-b - sqrt_det) * 0.5f;
		float t1 = (-b + sqrt_det) * 0.5f;

		// 엄청 큰 값을 주어 초기화.
		float cur_t = FLT_MAX;

		// 계산 오류 판별, t0 <0인 상황에서는 t1이 교점이다. 
		if (t0 > EPSILON)
			cur_t = t0;
		else if (t1 > EPSILON)
			cur_t = t1;

		// 가장 가까운 시간을 갱신하고, 가장 가까운 구의 인덱스 또한 리스트를 순회하면서 갱신한다. 
		if (cur_t < t)
		{
			t = cur_t;
			sidx = i;
		}
	}

	// 만약 교차하는 구 인덱스가 존재하면, true를 반환한다. 
	if (sidx >= 0)
		return true;

	return false;
}

/*!
 *	\brief 광선과 구의 교차점을 계산(굴절 광선의 내부 교차점 계산용)
 * 
 *	\param[in]	ray		내부 굴절 광선
 *	\param[in]	s		조사할 구
 * 
 *	\return	구와의 교차점의 위치를 반환한다.
 */
glm::vec3 intersect_line_sphere(DgLine ray, DgSphere s)
{
	float EPSILON = 1.0e-4f;

	// 광선과 구의 교차점을 계산한다. 
	glm::vec3 u = ray.p - s.Pos;

	float b = 2.0f * glm::dot(u, ray.v);
	float c = glm::dot(u, u) - s.Rad * s.Rad;
	float det = b * b - 4.0f * c;

	// 교차점이 없다면 원점을 반환한다. 
	if (det < 0.0f)
		return ray.Eval(0.0f);

	// 교차점을 구한다. 
	float sqrt_det = sqrtf(det);
	float t0 = (-b - sqrt_det) * 0.5f;
	float t1 = (-b + sqrt_det) * 0.5f;

	// EPSILON보다 작은 경우, 계산오류로 판단한다.
	// 그렇지 않은경우, 교점 중 음수가 아닌 가장 작은 시간에서의 좌표를  리턴한다. 
	if (t0 > EPSILON)
		return ray.Eval(t0);

	if (t1 > EPSILON)
		return ray.Eval(t1);

	return ray.Eval(0.0f);
}

/*!
 *	\brief 장면 속 가장 가까운 교차 평면 계산
 * 
 *	\param[in]	ray		광선
 *	\param[out]	pidx	가장 가까운 교차 평면의 인덱스가 저장됨
 * 	\param[out]	t		교차 시간이 저장됨
 * 
 *	\return	광선이 장면 속 평면과 교차하면 true, 아니면 false를 반환
 */
bool intersect_line_plane_all(DgLine ray, int& pidx, float& t)
{	
	float EPSILON = 1.0e-4f;

	pidx = -1;
	t = FLT_MAX;

	// 모든 면에 대해서 계산한다. 
	for (int i = 0; i < (int)PlaneList.size(); ++i)
	{
		const DgPlane& p = PlaneList[i];
		// 평면 방정식에 광선을 대입한다. 
		// denom은 n·ray.v로, 0이면 광선과 평면이 평행하다는 뜻이다.
		float denom = glm::dot(p.n, ray.v);

		// 너무 작은값은 평행하다고 가정하여 배제한다. 
		if (fabsf(denom) < EPSILON)
			continue;
		// 교점의 t값을 계산한다.
		float cur_t = -(glm::dot(p.n, ray.p) + p.d) / denom;

		// 기존의 t보다 더 작은경우, 더 먼저만나는 평면이므로 계속 갱신하는 작업을 해준다. 
		if (cur_t > EPSILON && cur_t < t)
		{
			t = cur_t;
			pidx = i;
		}
	}

	if (pidx >= 0)
		return true;

	return false;
}

/*! 
 *	\brief 교차점이 그림자 영역에 있는지 조사한다.
 * 
 *	\param[in]	P		교차점의 위치
 *	\param[in]	Light 	조사할 광원
 * 
 *	\return	교차점 P가 광원 Light의 그림자 영역에 포함된다면 true, 아니면 false를 반환한다.
 */
bool is_in_shadow(glm::vec3 P, const DgLight& Light)
{
	float EPSILON = 1.0e-4f;

	// 그림자 옵션이 비활성화 된 경우라면 false를 리턴한다. 
	if (!bShadow)
		return false;
	// 광원에서 교차점으로의 벡터이다. 
	glm::vec3 to_light = Light.Pos - P;
	// 해당 벡터의 길이. 
	float light_t = glm::length(to_light);

	// 길이가 너무 짧다면 광원과 겹쳐있다고 판단하여 배제한다. 
	if (light_t < EPSILON)
		return false;

	// 단위벡터로 만들어줌. 
	glm::vec3 light_dir = to_light / light_t;
	
	// 광원에서 교차점까지의 벡터이다. 
	DgLine shadow_ray(P + EPSILON * light_dir, light_dir);

	int sidx;
	float t_s;
	// 해당 벡터가 교차하는 구가 존재하는 경우 
	if (intersect_line_sphere_all(shadow_ray, sidx, t_s))
	{	
		// 교차하는 시점이 위에서 구한 교차점과 교차하는 시점보다 짧다면, 그림자 영역이다. 
		if (t_s < light_t)
			return true;
	}

	int pidx;
	float t_p;
	// 해당 벡터가 교차하는 면이 존재하는 경우
	if (intersect_line_plane_all(shadow_ray, pidx, t_p))
	{	
		// 교차하는 시점이 위에서 구한 교차점과 교차하는 시점보다 짧다면, 그림자 영역이다. 
		if (t_p < light_t)
			return true;
	}

	return false;
}

/*!
 *	\brief 교차점의 색상을 계산(그림자 효과 포함)
 *
 *	\param[in]	O 	시점의 위치
 *	\param[in]	P	교차점의 위치
 * 	\param[in]	N	교차점의 법선
 * 	\param[in]	Kd	난반사 계수
 * 	\param[in]	Ks	정반사 계수
 * 	\param[in]	Ns	정반사 지수
 *
 *	\return		교차점의 색상을 반환한다.
 */
glm::vec3 Phong(glm::vec3 O, glm::vec3 P, glm::vec3 N, glm::vec3 Kd, glm::vec3 Ks, float Ns)
{	
	// 최종색상을 우선 선언과 동시에 초기화해준다. 
	glm::vec3 C(0.0f);
	// 법선방향 정규화. 
	N = glm::normalize(N);
	// 시점방향 정규화. 
	glm::vec3 V = glm::normalize(O - P);

	// 존재하는 모든 광원들에 대해 수행. 
	for (int i = 0; i < (int)LightList.size(); ++i)
	{	 
		const DgLight& Light = LightList[i];
		// P에서 광원까지의 벡터. 
		glm::vec3 L = Light.Pos - P;
		float light_len = glm::length(L);

		if (light_len <= 0.0f)
			continue;
		// 방향벡터로 사용하기때문에 정규화해준다. 
		L = glm::normalize(L);

		// 난반사 계산에 사용할 인자다.  
		float NdotL = glm::dot(N, L);

		if (NdotL < 0.0f)
			NdotL = 0.0f;

		// 그림자 영역인 경우. 
		if (is_in_shadow(P, Light))
			continue;
		// 반사광 방향 벡터.
		glm::vec3 R = 2.0f * NdotL * N - L;
		R = glm::normalize(R);

		float RdotV = glm::dot(R, V);

		if (RdotV < 0.0f)
			RdotV = 0.0f;

		// 난반사와 정반사 성분 계산. 
		glm::vec3 diffuse = Kd * NdotL;
		glm::vec3 specular = Ks * powf(RdotV, Ns);
		// 광원들에 의한 색 누적. 
		C += Light.I * (diffuse + specular);
	}

	return C;
}
