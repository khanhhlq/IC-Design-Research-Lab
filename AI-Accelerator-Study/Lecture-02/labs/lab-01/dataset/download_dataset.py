# this script is used to download the MNIST dataset for the first practice of Lecture 02
from pathlib import Path
# Dùng thư viện torchvision để tải dataset về cho bài thực hành số 01 của Lecture 02
from torchvision import datasets, transforms
# Dùng thư viện pathlib để tạo đường dẫn đến thư mục chứa dữ liệu
root = Path(__file__).resolve().parent

# Tạo thư mục dataset chứa dữ liệu train
train_data = datasets.MNIST(
    root=root,
    train=True,
    download=True,
    transform=transforms.ToTensor()
)

# Tạo thư mục dataset chứa dữ liệu test
test_data = datasets.MNIST(
    root=root,
    train=False,
    download=True,
    transform=transforms.ToTensor()
)

# In ra số lượng ảnh train và test
print("Training images:", len(train_data))
print("Test images:", len(test_data))