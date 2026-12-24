Logic các file

platedetector.cpp

hàm construct gọi các biến và lấy dữ liệu

hàm chính detect trả về một vector các hình chữ nhật
- letterbox chỉnh scale của ảnh nhưng giữ nguyên tỉ lệ, thêm các viền để ảnh đạt kích cơ
- blob đưa về dạng mô hình có thể đọc được, ảnh với tham số là float, chuyển từ bgr sang rgb 
- decode giải ma trận 3 chiều do AI đưa (chuyển thành ma trận 5 x 8400) chuyển vị để mỗi đối tượng là 1 dòng, chỉnh lại các kích cỡ hình vuông mà ma trận trả về, đồng thời dịch từ tâm hình chữ nhật ra thành góc trái trên cùng của hình chữ nhật
lọc các hình chữ nhật với confidence thấp hơn confThres và thêm vào boxes và score


làm thế nào để nhận dạng một biển số vaf các hàm cần làm là gì dữ liệu đầu vào và ra là gì ? 

sử dụng AI -> cần dnn, opencv
-> dữ liệu của hàm construct cần địa chỉ mô hình AI, độ tin cậy tối thiểu, diện tích phần giao nhau tối thiểu và kích thước ảnh cố định phụ thuọco vào mô hình AI 

dưx liệu đầu vào ảnh (img) 
dưx liệu đầu ra một ô có tỉ lệ cao là biển số 

các hàm xử lý dectect tạo ra một vector chứa các ô có tiềm năng là biển số
- xử dụng ai để xử lý các ô có tiềm năng là biển số 

