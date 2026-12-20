#include <png.h>
#include <iostream>
#include <cstdlib>

using namespace std;

int main() {
    const char* input_file = "test.png";
    const char* output_file = "output.png";

    // 필터 선택.
    int filter_mode;
    cout << "필터를 선택하세요:\n";
    cout << "1: 반전 필터\n";
    cout << "2: 흑백 필터\n";
    cout << "3: 밝기 증가\n";
    cout << "입력: ";
    cin >> filter_mode;

    // 필터 강도 입력 받기.
    int percent;
    cout << "필터 강도를 1~100 사이로 입력하세요: ";
    cin >> percent;

    // 예외 처리: percent에 들어온 값이 1보다 작으면 1로, 100보다 크면 100으로 변경하여 계산.
    if (percent < 1) percent = 1;
    if (percent > 100) percent = 100;
    // 0.0 ~ 1.0 사이 소수로 변환.
    float p = percent / 100.0f;  

    // 파일 열기.
    FILE* fp = fopen(input_file, "rb");
    if (!fp) {
        cout << "test.png 파일을 열 수 없습니다.\n";
        return 1;
    }

    // PNG 파일을 읽기 위한 엔진 구조체 생성.
    png_structp png_ptr = png_create_read_struct(PNG_LIBPNG_VER_STRING, nullptr, nullptr, nullptr);
    
    // PNG 파일의 정보(폭, 높이, 색상 등)를 저장할 구조체 생성.
    png_infop info_ptr = png_create_info_struct(png_ptr);

    // 메모리 할당 실패 시.
    if (!png_ptr || !info_ptr) {
        cout << "PNG 구조체 생성 실패\n";
        fclose(fp);
        return 1;
    }
    
    // libpng 내부에서 에러 발생 시, 복구할 지점 설정.
    if (setjmp(png_jmpbuf(png_ptr))) {
        cout << "PNG 읽기 중 오류 발생\n";
        fclose(fp);
        return 1;
    }
    
    // libpng에 fp에서 PNG 데이터를 지정하는 함수.
    png_init_io(png_ptr, fp);
    // PNG 헤더 정보를 읽어서 inf_ptr에 저장하는 함수.
    png_read_info(png_ptr, info_ptr);

    //각각 PNG 이미지의 가로, 세로, 색상, 비트 수를 읽음.
    int width      = png_get_image_width(png_ptr, info_ptr);
    int height     = png_get_image_height(png_ptr, info_ptr);
    int color_type = png_get_color_type(png_ptr, info_ptr);
    int bit_depth  = png_get_bit_depth(png_ptr, info_ptr);

    /*
    8비트 미만의 그레이스케일 이미지는 png_set_expand_gray_1_2_4_to_8로 8비트로 확장한다.

    PNG_INFO_tRNS가 유효한 경우 png_set_tRNS_to_alpha로 투명도 정보를 알파 채널로 변환한다.

    알파 채널이 없는 경우 png_set_add_alpha를 통해 0xFF(완전 불투명) 알파 채널을 추가한다.

    비트 깊이가 16비트인 경우 png_set_strip_16을 사용하여 8비트로 줄인다.

    png_read_update_info를 호출하여 위 변환 결과를 반영한 최종 이미지 정보를 갱신한다.

    */

    // 팔레트 이미지를 RGB로 변환
    if (color_type == PNG_COLOR_TYPE_PALETTE)
        png_set_palette_to_rgb(png_ptr);

    // 흑백 비트 깊이 확장
    if (color_type == PNG_COLOR_TYPE_GRAY && bit_depth < 8)
        png_set_expand_gray_1_2_4_to_8(png_ptr);

    // 투명도 처리
    if (png_get_valid(png_ptr, info_ptr, PNG_INFO_tRNS))
        png_set_tRNS_to_alpha(png_ptr);

    // 불투명 채널 추가
    if (!(color_type & PNG_COLOR_MASK_ALPHA))
        png_set_add_alpha(png_ptr, 0xFF, PNG_FILLER_AFTER);

    // 16비트를 8비트로 변환
    if (bit_depth == 16)
        png_set_strip_16(png_ptr);

    // 앞서 설정한 변환을 적용.
    png_read_update_info(png_ptr, info_ptr);

    // 메모리 배열 생성.
    //이미지의 높이(height)만큼 png_bytep 포인터 배열을 동적 할당하여 각 행(row)을 가리키도록 한다.
    //각 행에 대해 png_get_rowbytes로 계산한 바이트 수만큼 메모리를 할당한다.
    png_bytep* rows = new png_bytep[height];
    for (int y = 0; y < height; y++)
        rows[y] = new png_byte[png_get_rowbytes(png_ptr, info_ptr)];

    // PNG 데이터 읽기.
    png_read_image(png_ptr, rows);
    fclose(fp);

    cout << "이미지 읽기 완료: " << width << "x" << height << "\n";

    // 필터 적용
    for (int y = 0; y < height; y++) {
        png_bytep row = rows[y];
        for (int x = 0; x < width; x++) {
            png_bytep px = &(row[x * 4]);

            png_byte r = px[0];
            png_byte g = px[1];
            png_byte b = px[2];

            switch (filter_mode) {
                case 1:  // 반전 필터
                {
                    // 정반대의 색으로 뒤집기 
                    int inverse_r = 255 - r;
                    int inverse_g = 255 - g;
                    int inverse_b = 255 - b;

                    // 반대색으로 p비율만큼 이동 
                    px[0] = r + (inverse_r - r) * p; 
                    px[1] = g + (inverse_g - g) * p;
                    px[2] = b + (inverse_b - b) * p;

                    break;
                }

                case 2:  // 흑백 필터
                {
                    // RGB 평균을 이용해 밝기 값 계산 
                    png_byte grey = (r + g + b) / 3;

                    // 회색 방향으로 p비율만큼 이동 
                    px[0] = r + (grey - r) * p; 
                    px[1] = g + (grey - g) * p; 
                    px[2] = b + (grey - b) * p; 
                    break;
                }

                case 3:  // 밝기 증가
                {
                    // 밝기 증가 최대값 50 중 p비율만큼 증가량 계산 (50은 과도한 밝기 변화를 막기 위한 임의의 값임)
                    int b_increase = (int)(50 * p);

                    // RGB 값에 b_increase만큼 더하여 밝기 증가 
                    px[0] = r + b_increase;
                    if(px[0] > 255) px[0] = 255;

                    px[1] = g + b_increase;
                    if(px[1] > 255) px[1] = 255;

                    px[2] = b + b_increase;
                    if(px[2] > 255) px[2] = 255;

                    break;
                    }

                default:
                    cout << "잘못된 필터 번호입니다.\n";
                    break;
            }
        }
    }    

    // PNG 저장
    FILE* out = fopen(output_file, "wb");
    if (!out) {
        cout << "output.png 저장 실패\n";
        return 1;
    }

    // PNG 쓰기용 엔진 구조체 생성.
    png_structp png_w = png_create_write_struct(PNG_LIBPNG_VER_STRING, nullptr, nullptr, nullptr);
    // 헤더 정보 담는 구조체 생성.
    png_infop info_w = png_create_info_struct(png_w);

    // 파일과 구조체 연결.
    png_init_io(png_w, out);

    // PNG 헤더 설정.
    png_set_IHDR(
        png_w, info_w,
        width, height,
        8,
        PNG_COLOR_TYPE_RGBA,
        PNG_INTERLACE_NONE,
        PNG_COMPRESSION_TYPE_BASE,
        PNG_FILTER_TYPE_BASE
    );

    // PNG 헤더 정보를 파일에 기록.
    png_write_info(png_w, info_w);
    // 픽셀 데이터를 파일에 기록.
    png_write_image(png_w, rows);
    // PNG 파일 쓰기 종료.
    png_write_end(png_w, nullptr);
    // 파일 포인터 닫기.
    fclose(out);

    cout << "필터 적용 완료\noutput.png 생성됨\n";

    // rows 메모리 해제.
    for (int y = 0; y < height; y++)
        delete[] rows[y];
    delete[] rows;

    // libpng 구조체 해제.
    png_destroy_read_struct(&png_ptr, &info_ptr, nullptr);
    png_destroy_write_struct(&png_w, &info_w);

    return 0;
}