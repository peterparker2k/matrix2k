// FilmRain.h: the code rain as the film draws it.
//
// The characters stand still in a fixed grid. A "writer" walks down a column
// and leaves a character in every cell. A "clearer" follows it at the same
// speed and empties the cells again, so the streak between them seems to fall.
// Some writers glow and keep changing their character, some streaks fade
// towards their end, some characters are written dim, and some keep flipping.
// The rain is not equally dense everywhere: busy groups of columns stand next
// to quiet lanes, and these wander slowly.
//
// The class only works out, frame by frame, what every cell shows. It draws
// nothing itself: the shows and the preview read the result with level() etc.
//////////////////////////////////////////////////////////////////////
#ifndef FILMRAIN_H_INCLUDED
#define FILMRAIN_H_INCLUDED

#include <stdlib.h>
#include <vector>

// how often things happen: per cent, density 1..FILM_DENSITY_MAX
struct FilmRainSettings
{
	int glow;		// writers that glow
	int fade;		// streaks that get darker towards their end
	int dim;		// characters that are written dark
	int flip;		// characters that keep changing
	int twin;		// writers that take a neighbour along at the same speed
	int density;	// how soon a free column gets its next writer
};
#define FILM_DENSITY_MAX	20

class FilmRain
{
public:
	enum {
		NONE=-1,					// level(): nothing here
		LEVEL_HEAD=15,				// glowing writer
		LEVEL_BRIGHT_LO=7,  LEVEL_BRIGHT_HI=10,		// normal characters
		LEVEL_DIM_LO=2,     LEVEL_DIM_HI=5,			// characters written dark
		FLIP_FRAMES=4,				// a flipping character changes this often
		FREE_ROWS=3,				// rows a clearer must be down before the next writer starts
		END_ROWS=4,					// length of a streak that runs out
		HURRY_ROWS=8,				// in a hurry, a writer may follow the one before this close
		LANE_COLUMNS=6,				// width of the busy groups and quiet lanes, about
		LANE_FRAMES=600				// they change this often (15 seconds)
	};

	FilmRain() : m_w(0), m_h(0), m_glyphs(1), m_frame(0), m_finishing(false), m_hurry(false), m_hurrySpeed(0) {}

	void init(int w, int h, int glyphs)
	{
		m_w=w; m_h=h; m_glyphs=glyphs>0 ? glyphs : 1;
		int cells=w*h;
		m_glyph.assign(cells,0);
		m_base.assign(cells,0);
		m_flip.assign(cells,0);
		m_level.assign(cells,(signed char)NONE);
		m_dist.assign(cells,0);
		m_flags.assign(cells,0);
		m_cols.assign(w,Column());
		restart(1,1.0f,1.0f);
	}

	// Empty screen. Every column gets its first writer within spreadFrames; it
	// crosses the screen with a speed between slow and fast (rows per frame).
	void restart(int spreadFrames, float slow, float fast)
	{
		m_frame=0;
		m_finishing=false;
		m_hurry=false;
		for (int x=0;x<m_w;x++){
			Column& c=m_cols[x];
			c.writers.clear();
			c.speed=0.25f+(rand()%76)/100.0f;				// 0.25 .. 1 rows per frame
			c.firstAt=spreadFrames>1 ? rand()%spreadFrames : 0;
			c.firstSpeed=slow+(fast-slow)*(rand()%101)/100.0f;
			c.started=false;
			c.hurried=true;
		}
		newLanes();
		for (int x=0;x<m_w;x++)
			m_cols[x].busy=m_cols[x].busyNext;
	}

	// In a hurry every column, the quiet lanes too, gets one writer right away,
	// at least this fast: the Faces show writes its picture this way.
	void hurry(float rowsPerFrame)
	{
		m_hurry=true;
		m_hurrySpeed=rowsPerFrame;
		for (int x=0;x<m_w;x++) m_cols[x].hurried=false;
	}
	void calm()		{ m_hurry=false; }

	// No new writers; the streaks on screen run out, at least this fast. Their
	// clearers catch up with the writers, so a long streak does not take longer.
	void finish(float rowsPerFrame)
	{
		m_finishing=true;
		for (int x=0;x<m_w;x++)
			for (size_t i=0;i<m_cols[x].writers.size();i++)
				if (m_cols[x].writers[i].speed<rowsPerFrame)
					m_cols[x].writers[i].speed=rowsPerFrame;
	}

	// no streak is left on screen
	bool empty() const
	{
		for (int x=0;x<m_w;x++)
			for (size_t i=0;i<m_cols[x].writers.size();i++)
				if ((int)m_cols[x].writers[i].y-(int)m_cols[x].writers[i].length<m_h)
					return false;
		return true;
	}

	// one frame
	void step(const FilmRainSettings& s)
	{
		m_frame++;
		m_level.assign(m_level.size(),(signed char)NONE);
		m_flags.assign(m_flags.size(),0);
		for (int x=0;x<m_w;x++){
			Column& c=m_cols[x];
			for (size_t i=0;i<c.writers.size();i++)
				moveWriter(x,c.writers[i],s);
			// writers whose streak and bar have left the screen
			for (size_t i=c.writers.size();i-->0;){
				const Writer& w=c.writers[i];
				if ((int)w.y-(int)w.length-w.bar>=m_h)
					c.writers.erase(c.writers.begin()+i);
			}
		}
		if (m_finishing)
			return;
		if (m_frame%LANE_FRAMES==0)
			newLanes();
		for (int x=0;x<m_w;x++){
			Column& c=m_cols[x];
			c.busy+=(c.busyNext-c.busy)*0.01f;				// the lanes wander slowly
			if (!c.started){								// first writer: fills the screen
				if (m_frame>c.firstAt){
					c.started=true;
					spawn(x,c.firstSpeed,0.0f,s,true);
				}
				continue;
			}
			bool eager= m_hurry && !c.hurried;
			float busy= eager ? 1.0f : c.busy;
			int density= eager ? (int)FILM_DENSITY_MAX : s.density;
			if (!isFree(x,eager) || rand()%10000>=(int)(density*30*busy))
				continue;
			float speed= eager && c.speed<m_hurrySpeed ? m_hurrySpeed : c.speed;
			float y=(float)-(rand()%3);
			spawn(x,speed,y,s,false);
			c.hurried=true;
			if (x+1<m_w && m_cols[x+1].started && rand()%100<s.twin && isFree(x+1,eager)){
				spawn(x+1,speed,y-(float)(rand()%2),s,false);
				m_cols[x+1].hurried=true;
			}
		}
	}

	// --- what the last step() left in a cell ---
	int  level(int x, int y) const		{ return m_level[y*m_w+x]; }	// NONE or 0..15
	int  glyph(int x, int y) const		{ return m_glyph[y*m_w+x]; }
	int  rowsBehindHead(int x, int y) const { return m_dist[y*m_w+x]; }
	bool isHead(int x, int y) const		{ return (m_flags[y*m_w+x]&FLAG_HEAD)!=0; }	// glowing writer
	bool inBar(int x, int y) const		{ return (m_flags[y*m_w+x]&FLAG_BAR)!=0; }	// black bar behind a clearer

private:
	enum { FLAG_HEAD=1, FLAG_BAR=2 };
	struct Writer
	{
		float y;			// row of the writer, may be above or below the screen
		float speed;		// rows per frame
		float length;		// rows between writer and clearer
		int   bar;			// rows of black that follow the clearer (Faces show)
		int   written;		// last row that got its character
		bool  glow, fade;
	};
	struct Column
	{
		std::vector<Writer> writers;
		float speed;		// every writer of this column moves at this speed
		int   firstAt;		// frame of the first writer after restart()
		float firstSpeed;
		bool  started;
		float busy, busyNext;	// 0..1: how readily this column gets a new writer, now and soon
		bool  hurried;			// it has got its writer since hurry()
	};

	int m_w, m_h, m_glyphs, m_frame;
	bool m_finishing, m_hurry;
	float m_hurrySpeed;
	std::vector<Column> m_cols;
	std::vector<unsigned char> m_glyph;		// character standing in the cell
	std::vector<unsigned char> m_base;		// level it was written with
	std::vector<unsigned char> m_flip;		// it keeps changing
	std::vector<signed char>   m_level;		// result of this frame
	std::vector<unsigned short> m_dist;
	std::vector<unsigned char> m_flags;

	static int between(int lo, int hi) { return lo+rand()%(hi-lo+1); }

	// Busy groups and quiet lanes: random values every few columns, smooth in
	// between. About one column in five is quiet, a third is fully busy.
	void newLanes()
	{
		float left=(rand()%101)/100.0f, right=(rand()%101)/100.0f;
		for (int x=0;x<m_w;x++){
			int part=x%LANE_COLUMNS;
			if (part==0 && x>0){
				left=right;
				right=(rand()%101)/100.0f;
			}
			float v=left+(right-left)*part/(float)LANE_COLUMNS;
			float busy=0.08f+(v-0.25f)*2.2f;
			m_cols[x].busyNext= busy<0.08f ? 0.08f : (busy>1.0f ? 1.0f : busy);
		}
	}

	bool isFree(int x, bool eager) const
	{
		const Column& c=m_cols[x];
		for (size_t i=0;i<c.writers.size();i++){
			const Writer& w=c.writers[i];
			if (eager ? (int)w.y<HURRY_ROWS : (int)w.y-(int)w.length<FREE_ROWS)
				return false;
		}
		return true;
	}

	void spawn(int x, float speed, float y, const FilmRainSettings& s, bool first)
	{
		Writer w;
		w.y=y;
		w.speed=speed;
		// one streak in four is short: its clearer starts soon after the writer
		if (!first && rand()%4==0)
			w.length=(float)between(4,m_h/4>4 ? m_h/4 : 4);
		else
			w.length=(float)between(m_h/3>4 ? m_h/3 : 4, m_h+m_h/3);
		w.bar=between(m_h/5,m_h*7/10);
		w.written=(int)y-1;
		w.glow=rand()%100<s.glow;
		w.fade=rand()%100<s.fade;
		m_cols[x].writers.push_back(w);
	}

	void moveWriter(int x, Writer& w, const FilmRainSettings& s)
	{
		w.y+=w.speed;
		if (m_finishing && w.length>END_ROWS){			// the clearer catches up
			w.length-=m_h/60.0f;
			if (w.length<END_ROWS) w.length=(float)END_ROWS;
		}
		int head=(int)w.y;
		if (w.y<0) head=-1;								// still above the screen
		for (int r=w.written+1;r<=head;r++){			// new characters under the writer
			if (r<0 || r>=m_h) continue;
			int i=r*m_w+x;
			m_glyph[i]=(unsigned char)(rand()%m_glyphs);
			m_base[i]=(unsigned char)(rand()%100<s.dim ? between(LEVEL_DIM_LO,LEVEL_DIM_HI)
			                                           : between(LEVEL_BRIGHT_LO,LEVEL_BRIGHT_HI));
			m_flip[i]=(unsigned char)(rand()%100<s.flip);
		}
		if (head>w.written) w.written=head;
		int length=(int)w.length;
		int clearer=head-length;						// first row above the streak
		int top=clearer+1<0 ? 0 : clearer+1;
		int bottom=head<m_h-1 ? head : m_h-1;
		for (int r=top;r<=bottom;r++){
			int i=r*m_w+x;
			int k=head-r;
			int level=m_base[i];
			if (w.fade)
				level=(int)(level*(1.0f-(float)k/(float)(length+1))+0.5f);
			if (m_flip[i] && (m_frame+r*7+x*3)%FLIP_FRAMES==0)
				m_glyph[i]=(unsigned char)(rand()%m_glyphs);
			if (k==0 && w.glow){
				level=LEVEL_HEAD;
				m_glyph[i]=(unsigned char)(rand()%m_glyphs);	// changes all the time
				m_flags[i]|=FLAG_HEAD;
			}
			m_level[i]=(signed char)level;
			m_dist[i]=(unsigned short)k;
		}
		int barTop=clearer-w.bar+1<0 ? 0 : clearer-w.bar+1;
		int barBottom=clearer<m_h-1 ? clearer : m_h-1;
		for (int r=barTop;r<=barBottom;r++)
			m_flags[r*m_w+x]|=FLAG_BAR;
	}
};

#endif
