/*
> 10,10    # 向右下移动10个单位
> l        # 按下左键
> 20,20    # 按住左键移动
> L        # 释放左键
> q        # 退出程序
*/
#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <linux/uhid.h>
#include <stdlib.h>

// 鼠标报告描述符
char MOUSE_REPORT_DESC[] = {
    0x05, 0x01,       // USAGE_PAGE (Generic Desktop)
    0x09, 0x02,       // USAGE (Mouse)
    0xa1, 0x01,       // COLLECTION (Application)
    0x09, 0x01,       //   USAGE (Pointer)
    0xa1, 0x00,       //   COLLECTION (Physical)
    0x05, 0x09,       //     USAGE_PAGE (Button)
    0x19, 0x01,       //     USAGE_MINIMUM (Button 1)
    0x29, 0x03,       //     USAGE_MAXIMUM (Button 3)
    0x15, 0x00,       //     LOGICAL_MINIMUM (0)
    0x25, 0x01,       //     LOGICAL_MAXIMUM (1)
    0x75, 0x01,       //     REPORT_SIZE (1)
    0x95, 0x03,       //     REPORT_COUNT (3)
    0x81, 0x02,       //     INPUT (Data,Var,Abs)
    0x95, 0x01,       //     REPORT_COUNT (1)
    0x75, 0x08,       //     REPORT_SIZE (8)
    0x81, 0x03,       //     INPUT (Cnst,Var,Abs)
    0x05, 0x01,       //     USAGE_PAGE (Generic Desktop)
    0x09, 0x30,       //     USAGE (X)
    0x09, 0x31,       //     USAGE (Y)
    0x16, 0x00,       //     LOGICAL_MINIMUM (0)
    0x26, 0xff, 0x00, //     LOGICAL_MAXIMUM (255)
    0x75, 0x08,       //     REPORT_SIZE (8)
    0x95, 0x02,       //     REPORT_COUNT (2)
    0x81, 0x06,       //     INPUT (Data,Var,Rel)
    0xc0,             //   END_COLLECTION
    0xc0              // END_COLLECTION
};


int create_device(int fd, const char* name, const char* report_desc, size_t report_desc_size) {
    struct uhid_event ev;
    memset(&ev, 0, sizeof(ev));

    ev.type = UHID_CREATE;
    strncpy((char*)ev.u.create.name, name, sizeof(ev.u.create.name) - 1);
    ev.u.create.rd_data = report_desc;
    ev.u.create.rd_size = report_desc_size;
    ev.u.create.bus = BUS_USB;
    ev.u.create.vendor = 0x1234;
    ev.u.create.product = 0x5678;
    ev.u.create.version = 1;
    ev.u.create.country = 0;

    if (write(fd, &ev, sizeof(ev)) < 0) {
        perror("write UHID_CREATE");
        return -1;
    }
    return 0;
}

int send_report(int fd, const char* report, size_t report_size) {
    struct uhid_event ev;
    memset(&ev, 0, sizeof(ev));

    ev.type = UHID_INPUT;
    ev.u.input.size = report_size;
    memcpy(ev.u.input.data, report, report_size);

    if (write(fd, &ev, sizeof(ev)) < 0) {
        perror("write UHID_INPUT");
        return -1;
    }
    return 0;
}

void print_usage() {
    printf("使用说明:\n");
    printf("  x,y    - 移动鼠标（x和y可以是负数）\n");
    printf("  l/r/m  - 按下左/右/中键\n");
    printf("  L/R/M  - 释放左/右/中键\n");
    printf("  q      - 退出程序\n");
    printf("  h      - 显示帮助\n\n");
}

int main() {
    int mouse_fd = open("/dev/uhid", O_RDWR);
    if (mouse_fd < 0) {
        perror("open /dev/uhid for mouse");
        return 1;
    }

    if (create_device(mouse_fd, "Virtual Mouse", MOUSE_REPORT_DESC, sizeof(MOUSE_REPORT_DESC)) < 0) {
        close(mouse_fd);
        return 1;
    }

    printf("虚拟鼠标已创建\n");
    print_usage();

    char buf[200];
    signed char mouse_report[] = {0x00, 0x00, 0x00};  // 初始状态：无按键，无移动
    char release[] = {0x00, 0x00, 0x00};              // 释放所有按键

    while (1) {
        printf("> ");
        fflush(stdout);
        
        if (fgets(buf, sizeof(buf), stdin) == NULL) {
            break;
        }

        // 移除换行符
        buf[strcspn(buf, "\n")] = 0;

        // 处理命令
        if (buf[0] == 'q') {
            break;
        } else if (buf[0] == 'h') {
            print_usage();
            continue;
        }

        // 解析坐标移动
        int x = 0, y = 0;
        if (sscanf(buf, "%d,%d", &x, &y) == 2) {
            // 限制移动范围
            if (x > 127) x = 127;
            if (x < -127) x = -127;
            if (y > 127) y = 127;
            if (y < -127) y = -127;

            mouse_report[1] = (signed char)x;
            mouse_report[2] = (signed char)y;
        }
        // 处理按键
        else if (strlen(buf) == 1) {
            switch(buf[0]) {
                case 'l': mouse_report[0] |= 0x01; break;  // 左键按下
                case 'L': mouse_report[0] &= ~0x01; break; // 左键释放
                case 'r': mouse_report[0] |= 0x02; break;  // 右键按下
                case 'R': mouse_report[0] &= ~0x02; break; // 右键释放
                case 'm': mouse_report[0] |= 0x04; break;  // 中键按下
                case 'M': mouse_report[0] &= ~0x04; break; // 中键释放
                default:
                    printf("未知命令\n");
                    continue;
            }
        } else {
            printf("无效输入\n");
            continue;
        }

        // 发送报告
        if (send_report(mouse_fd, mouse_report, sizeof(mouse_report)) < 0) {
            close(mouse_fd);
            return 1;
        }

        // 如果只是移动，发送释放报告以清除移动状态
        if (sscanf(buf, "%d,%d", &x, &y) == 2) {
            usleep(10000);  // 短暂延迟
            if (send_report(mouse_fd, release, sizeof(release)) < 0) {
                close(mouse_fd);
                return 1;
            }
        }
    }

    // 发送最终释放报告
    if (send_report(mouse_fd, release, sizeof(release)) < 0) {
        close(mouse_fd);
        return 1;
    }

    close(mouse_fd);
    return 0;
}
