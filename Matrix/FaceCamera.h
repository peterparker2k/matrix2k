// FaceCamera.h: camera route of the Faces show.
// Used by the show itself and by the path preview in the settings dialog,
// so the preview moves exactly like the screensaver. No Windows code in here.
//////////////////////////////////////////////////////////////////////
#ifndef FACECAMERA_H_INCLUDED
#define FACECAMERA_H_INCLUDED

#include <algorithm>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <vector>

#define FACE_MODE_MIXED	0
#define FACE_MODE_PAN	1
#define FACE_MODE_ZOOM	2

#define CAM_SPEED		0.15f	// path length units (view widths) per second
#define CAM_TILT_MAX	8.0f	// degrees
#define CAM_TILT_GAIN	40.0f	// degrees per (view widths / s^2) of sideways acceleration

struct FacePoint { float x,y,r; };	// centre and radius in picture pixels

class FaceCamera
{
public:
	float x, y, w, angle;		// current view: centre, width (picture px), tilt (degrees)

	FaceCamera() : x(0), y(0), w(1), angle(0), m_wFull(1), m_holdMs(0),
		m_mode(FACE_MODE_MIXED), m_tilt(true), m_seg(0), m_running(false),
		m_segStart(0), m_paused(0), m_segDur(0), m_segZoom(false),
		m_rho(0), m_r0(0), m_dist(0), m_s(0),
		m_tiltVx(0), m_tiltAx(0), m_tiltX(0), m_tiltLast(0) {}

	// "x,y,r;x,y,r;..." <-> list
	static std::vector<FacePoint> parse(const std::string& text)
	{
		std::vector<FacePoint> list;
		const char* p=text.c_str();
		while (*p){
			FacePoint fp;
			if (sscanf(p,"%f,%f,%f",&fp.x,&fp.y,&fp.r)==3 && fp.r>0)
				list.push_back(fp);
			while (*p && *p!=';') p++;
			if (*p==';') p++;
		}
		return list;
	}
	static std::string format(const std::vector<FacePoint>& list)
	{
		std::string text;
		for (size_t i=0;i<list.size();i++){
			char tmp[64];
			sprintf(tmp,"%s%d,%d,%d",i?";":"",(int)(list[i].x+0.5f),(int)(list[i].y+0.5f),(int)(list[i].r+0.5f));
			text+=tmp;
		}
		return text;
	}
	// view width that shows the whole picture / that keeps a circle fully visible
	static float fullWidth(float picW, float picH, float aspect){ return std::max(picW,picH*aspect); }
	static float viewWidth(float r, float aspect, float full)
	{
		return std::min(full, aspect>=1 ? 2*r*aspect : 2*r);
	}

	void setup(const std::vector<FacePoint>& points, float picW, float picH, float aspect,
	           int mode, bool tilt, float holdMs)
	{
		m_wFull=fullWidth(picW,picH,aspect);
		m_mode=mode; m_tilt=tilt; m_holdMs=holdMs;
		m_points.clear();
		for (size_t i=0;i<points.size();i++){
			View v; v.x=points[i].x; v.y=points[i].y;
			v.w=viewWidth(points[i].r,aspect,m_wFull);
			m_points.push_back(v);
		}
		// the route always ends on the whole picture before it starts over
		View full; full.x=picW/2; full.y=picH/2; full.w=m_wFull;
		m_points.push_back(full);
		m_seg=0; m_running=false; m_paused=0;
		x=m_points[0].x; y=m_points[0].y; w=m_points[0].w; angle=0;
		m_tiltLast=0; m_tiltVx=m_tiltAx=0;
	}

	// remembers the position within the current move; the next update() continues there
	void pause(unsigned int now)
	{
		m_paused= m_running ? now-m_segStart : 0;
		m_running=false;
		m_tiltLast=0; m_tiltVx=m_tiltAx=0;
	}

	void update(unsigned int now)
	{
		int n=(int)m_points.size();
		if (n==0) return;
		if (!m_running){
			startSegment(now, m_paused==0);
			m_segStart=now-m_paused;
			m_paused=0;
			m_running=true;
		}
		while (now-m_segStart>=m_segDur){
			m_segStart+=(unsigned int)m_segDur;
			m_seg=(m_seg+1)%n;
			startSegment(m_segStart,true);
		}
		const View& a=m_points[m_seg%n];
		const View& b=m_points[(m_seg+1)%n];
		float t=(float)(now-m_segStart);
		float u=0;
		if (t>m_holdMs && m_segDur>m_holdMs){
			u=(t-m_holdMs)/(m_segDur-m_holdMs);
			u=u*u*(3-2*u);					// ease in and out
		}
		if (!m_segZoom){
			x=a.x+(b.x-a.x)*u;
			y=a.y+(b.y-a.y)*u;
			w=a.w*powf(b.w/a.w,u);			// zoom changes evenly on screen
		}else{
			float rho2=m_rho*m_rho, sv=u*m_s;
			float f=(a.w/rho2*coshf(m_r0)*tanhf(m_rho*sv+m_r0) - a.w/rho2*sinhf(m_r0))/m_dist;
			x=a.x+(b.x-a.x)*f;
			y=a.y+(b.y-a.y)*f;
			w=a.w*coshf(m_r0)/coshf(m_rho*sv+m_r0);
			if (u>=1){ x=b.x; y=b.y; w=b.w; }
		}
		if (w>m_wFull) w=m_wFull;
		updateTilt(now);
	}

private:
	struct View { float x,y,w; };
	std::vector<View> m_points;
	float m_wFull, m_holdMs;
	int   m_mode;
	bool  m_tilt;
	int   m_seg;					// current move: from m_points[m_seg] to the next
	bool  m_running;
	unsigned int m_segStart, m_paused;
	float m_segDur;					// ms incl. hold
	bool  m_segZoom;				// zoom move (van Wijk & Nuij) or plain pan
	float m_rho, m_r0, m_dist, m_s;	// zoom move parameters
	float m_tiltVx, m_tiltAx, m_tiltX;
	unsigned int m_tiltLast;

	// Sets up the move from m_points[m_seg] to the next point.
	// Mixed mode: short hops pan, long ones zoom out and in again.
	void startSegment(unsigned int now, bool chooseType)
	{
		int n=(int)m_points.size();
		const View& a=m_points[m_seg%n];
		const View& b=m_points[(m_seg+1)%n];
		float dx=b.x-a.x, dy=b.y-a.y;
		float dist=sqrtf(dx*dx+dy*dy);
		float wAvg=(a.w+b.w)/2;
		float len=dist/wAvg + fabsf(logf(b.w/a.w));

		if (chooseType){		// a resumed move keeps its type
			float pZoom=dist/wAvg-0.4f;		// 0 below 0.4 view widths, 1 above 1.4
			if (m_mode==FACE_MODE_PAN)  pZoom=0;
			if (m_mode==FACE_MODE_ZOOM) pZoom=2;
			m_segZoom= n>1 && dist>1 && (rand()%1000)/1000.0f < pZoom;
		}
		if (m_segZoom){
			// van Wijk & Nuij smooth zoom-pan; raise rho until it stays inside the picture
			m_dist=dist;
			m_segZoom=false;
			for (m_rho=1.42f; m_rho<6; m_rho*=1.2f){
				float rho2=m_rho*m_rho, q=rho2*rho2*dist*dist, d=b.w*b.w-a.w*a.w;
				float b0=(d+q)/(2*a.w*rho2*dist);
				float b1=(d-q)/(2*b.w*rho2*dist);
				m_r0=-asinhf(b0);
				float r1=-asinhf(b1);
				m_s=(r1-m_r0)/m_rho;
				float peak = (m_r0<0 && r1>0) ? a.w*coshf(m_r0) : std::max(a.w,b.w);
				if (peak<=m_wFull){ m_segZoom=true; break; }
			}
			if (m_segZoom)			// otherwise there is no room to zoom out: pan
				len=std::max(m_s,len*0.8f);
		}
		m_segStart=now;
		m_segDur=std::max(m_holdMs + len/CAM_SPEED*1000.0f, 50.0f);	// never 0
	}

	// bank into sideways acceleration, measured in view widths (screen space)
	void updateTilt(unsigned int now)
	{
		if (!m_tilt){ angle=0; return; }
		if (m_tiltLast!=0 && now!=m_tiltLast){
			float dt=(now-m_tiltLast)/1000.0f;
			float vx=(x-m_tiltX)/w/dt;
			float ax=(vx-m_tiltVx)/dt;
			m_tiltVx=vx;
			m_tiltAx+=(ax-m_tiltAx)*0.08f;		// smooth
			float target=-CAM_TILT_GAIN*m_tiltAx;
			if (target> CAM_TILT_MAX) target= CAM_TILT_MAX;
			if (target<-CAM_TILT_MAX) target=-CAM_TILT_MAX;
			angle+=(target-angle)*0.1f;
		}
		m_tiltX=x;
		m_tiltLast=now;
	}
};

#endif
