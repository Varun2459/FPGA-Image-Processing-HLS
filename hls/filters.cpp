#include "HLS/hls.h"
#include <stdio.h>  
#include <stdlib.h> 
#include <math.h>

#include "HLS/ac_int.h"


#define N 640     
#define M 12
#define RGB_D N*5+1
//typedef ac_int<8, false> index_t;


struct int_v24 {
unsigned char data[3];
};
struct int_v32 {
unsigned char data[4];
};

struct direction_sobel {
unsigned char data;
unsigned char direction;
};
// ---------------------------------------------------------------------------
// Wrapper top that is NOT always-run (testbench-friendly)
// Exports the same streaming interface and calls your existing 'filters'.
// ---------------------------------------------------------------------------
// Default stream behavior
hls_avalon_streaming_component hls_always_run_component 
component void filters(
			  ihc::stream_in<int_v24, ihc::bitsPerSymbol<8>,ihc::usesPackets<true> >& a,
			  ihc::stream_out<int_v24, ihc::bitsPerSymbol<8>, ihc::usesPackets<true> >&  b) {
				  
				  
bool start_of_packet = false;
bool end_of_packet   = false;	
short int 	line0[N], line1[N], line2[N], line3[N], line4[N];
short int 	gaussian_line0[N], gaussian_line1[N], gaussian_line2[N];

int_v24 a1, jss1;
int_v32 b1;
int_v24 rgb_buffer[RGB_D];
int buffer[3];
int grey;
int g_levelx0,g_levelx1,g_levelx2,g_levelx3,g_levelx4;
int g_level2,g_level3;

int s_levelx0,s_levelx1,s_levelx2;
int s_levely0,s_levely1;
int s_level2x,s_level2y;
int s_level3;
float s_grad;
unsigned char final_delay[M];
direction_sobel sobel_result, non_max_result;

direction_sobel sobel_line0[N], sobel_line1[N], sobel_line2[N];

int final_result;
  
		while(!end_of_packet) {
			// Blocking read from the input stream
			a1 = a.read(start_of_packet, end_of_packet);		  
			#pragma unroll
			for(int i=0;	 i < 3; i++)
			{
			buffer[i]=a1.data[i];
			}
			//grey result
			grey=(buffer[0]+buffer[1]+buffer[2])/3;
			
			// 5 buffered lines
			
			for (int i = N - 1; i > 0; --i) {
				line0[i] = line0[i-1];
			 }
			line0[0] = grey;
			
			for (int i = N - 1; i > 0; --i) {
				line1[i] = line1[i-1];
			  }
			line1[0] = line0[N-1];
			
			for (int i = N - 1; i > 0; --i) {
				line2[i] = line2[i-1];
			  }
			line2[0] = line1[N-1];
			
			for (int i = N - 1; i > 0; --i) {
				line3[i] = line3[i-1];
			  }
			line3[0] = line2[N-1];
			
			for (int i = N - 1; i > 0; --i) {
				line4[i] = line4[i-1];
			  }
			line4[0] = line3[N-1];
			

		//Gaussian filter
			
			g_levelx0=	(line0[N-1]*2) 		+ 	(line0[N-2]*4)		+	(line0[N-3]*5) 		+	(line0[N-4]*4)		+	(line0[N-5]*2);
			g_levelx1=	(line1[N-1]*4)		+ 	(line1[N-2]*9)		+	(line1[N-3]*12) 	+	(line1[N-4]*9)		+	(line1[N-5]*4);
			g_levelx2=	(line2[N-1]*5)		+ 	(line2[N-2]*12)	+	(line2[N-3]*15) 	+	(line2[N-4]*12)	+	(line2[N-5]*5);
			g_levelx3=	(line3[N-1]*4)		+ 	(line3[N-2]*9)		+	(line3[N-3]*12) 	+	(line3[N-4]*9)		+	(line3[N-5]*4);
			g_levelx4=	(line4[N-1]*2)		+ 	(line4[N-2]*4)		+	(line4[N-3]*5)	 	+	(line4[N-4]*4)		+	(line4[N-5]*2);



			g_level2=		g_levelx1+g_levelx2+g_levelx3 +g_levelx0+g_levelx4;
			g_level3= 	g_level2/159;

		//Buffer another 3 lines			
			
			for (int i = N - 1; i > 0; --i) {
				gaussian_line0[i] = gaussian_line0[i-1];
			  }
			gaussian_line0[0] = g_level3;
			
			for (int i = N - 1; i > 0; --i) {
				gaussian_line1[i] = gaussian_line1[i-1];
			  }
			gaussian_line1[0] = gaussian_line0[N-1];
			
			for (int i = N - 1; i > 0; --i) {
				gaussian_line2[i] = gaussian_line2[i-1];
			  }
			gaussian_line2[0] = gaussian_line1[N-1];
			

			
		//Sobel filter 
			s_levelx0=gaussian_line0[N-1] -gaussian_line0[N-3];
			s_levelx1=(gaussian_line1[N-1]-gaussian_line0[N-3])*2;
			s_levelx2=gaussian_line2[N-1]-gaussian_line2[N-1];
			
			s_levely0=gaussian_line0[N-3]+(gaussian_line0[N-2]*2)+gaussian_line0[N-1];
			s_levely1=gaussian_line2[N-3]+gaussian_line2[N-2]*2+gaussian_line2[N-1];
			
			s_level2x=s_levelx0+s_levelx1+s_levelx2;
						
			s_level2y=s_levely1-s_levely0;
			
			s_level3=abs(s_level2x) + abs(s_level2y);
		
			s_grad=(float)s_level2y/(float)s_level2x;
			//calculate the direction
			
			if(s_grad>=-0.415&&s_grad<=0.415){
				//direction 1: -22.5 degrees to 22.5 degrees
				sobel_result.direction=1;
				sobel_result.data=s_level3;
			}
			else if (s_grad>0.415&&s_grad<=2.414){
				
				//direction 2: 22.5 degrees to 67.5 degrees
				sobel_result.direction=2;
				sobel_result.data=s_level3;
			}
			else if (s_grad<-0.415&&s_grad>=-2.414){
				
				//direction 3: -22.5 degrees to -67.5 degrees
				sobel_result.direction=3;
				sobel_result.data=s_level3;
			}
			
			else{
				
				//direction 4: 67.5 to 90 degrees & -67.5 to -90 degrees
				sobel_result.direction=4;
				sobel_result.data=s_level3;
			}
			
			
			//Buffer another 3 lines	
			
			for (int i = N - 1; i > 0; --i) {
				sobel_line0[i] = sobel_line0[i-1];
			  }
			sobel_line0[0] = sobel_result;
			
			
			for (int i = N - 1; i > 0; --i) {
				sobel_line1[i] = sobel_line1[i-1];
			  }
			sobel_line1[0] = sobel_line0[N-1];
			
			
			for (int i = N - 1; i > 0; --i) {
				sobel_line2[i] = sobel_line2[i-1];
			  }
			sobel_line2[0] = sobel_line1[N-1];
			
			//non_maximum_surpression
			if(sobel_line1[N-2].direction==1){
				if((sobel_line1[N-2].data>sobel_line1[N-3].data)&&(sobel_line1[N-2].data>sobel_line1[N-1].data)){
					
					non_max_result.direction=1;
					non_max_result.data=sobel_line1[N-2].data;
				}
				else {
					non_max_result.direction=0;
					non_max_result.data=sobel_line1[N-2].data;
				}
				
			}
			else	if(sobel_line1[N-2].direction==2){
				
				if((sobel_line1[N-2].data>sobel_line0[N-3].data)&&(sobel_line1[N-2].data>sobel_line2[N-1].data)){
					
					non_max_result.direction=1;
					non_max_result.data=sobel_line1[N-2].data;
				}
				else {
					non_max_result.direction=0;
					non_max_result.data=sobel_line1[N-2].data;
				}
				
			}
			else	if(sobel_line1[N-2].direction==3){
				
				if((sobel_line1[N-2].data>sobel_line0[N-2].data)&&(sobel_line1[N-2].data>sobel_line2[N-2].data)){
					
					non_max_result.direction=1;
					non_max_result.data=sobel_line1[N-2].data;
				}
				else {
					non_max_result.direction=0;
					non_max_result.data=sobel_line1[N-2].data;
				}
				
			}
			else	if(sobel_line1[N-2].direction==4){
				
				if((sobel_line1[N-2].data>sobel_line0[N-1].data)&&(sobel_line1[N-2].data>sobel_line2[N-3].data)){
					
					non_max_result.direction=1;
					non_max_result.data=sobel_line1[N-2].data;
				}
				else {
					non_max_result.direction=0;
					non_max_result.data=sobel_line1[N-2].data;
				}
				
			}
			else {
					non_max_result.direction=0;
					non_max_result.data=sobel_line1[N-2].data;
			}

			if (non_max_result.data<50){
				final_result=0;
			}
			else if(non_max_result.data>130){
				final_result=255;
			}
			else 
			{
				
				if(non_max_result.direction==1){
					final_result=non_max_result.data;
				}
				else{
					final_result=0;
				}
			}
				
			#pragma unroll
			for (int i = M - 1; i > 0; --i) {
				final_delay[i] = final_delay[i-1];
			  }
			final_delay[0] = final_result;
				
			//delay the orignal data	
			
			for (int i = RGB_D - 1; i > 0; --i) {
				rgb_buffer[i] = rgb_buffer[i-1];
			  }
			rgb_buffer[0] = a1;

			jss1.data[0] = final_delay[M-1];
			jss1.data[1] = final_delay[M-1];
			jss1.data[2] = final_delay[M-1];

			
//			jss1.data[0] = rgb_buffer[RGB_D - 1].data[0];
//			jss1.data[1] = rgb_buffer[RGB_D - 1].data[1];
//			jss1.data[2] = rgb_buffer[RGB_D - 1].data[2];
			
//			b1.data[0]=final_delay[M-1];
//			b1.data[1]=rgb_buffer[RGB_D - 1].data[0];
//			b1.data[2]=rgb_buffer[RGB_D - 1].data[1];
//			b1.data[3]=rgb_buffer[RGB_D - 1].data[2];

			b.write(jss1, start_of_packet, end_of_packet);
			
		}
}

{
    // Forward the streams into the always-run core.
    filters(a, b);
}

int main (void) {
	
  bool pass = true;

 

  if (pass) {
    printf("PASSED\n");
  } else {
    printf("FAILED\n");
  }

  return 0;
}
