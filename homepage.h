String homePagePart1 = F(R"=====(
<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="utf-8">
    <meta name="viewport" content="width=device-width, initial-scale=1">

    <title>Busker Bruscar</title>

    <style>
        body {
            background-color: DodgerBlue;
            font-family: Arial;
            text-align: center;
            color: navy;
        }

        h1 {
            font-size: 40px;
        }

        p {
            font-size: 25px;
        }
    </style>
</head>

<body>
    <h1>Busker Bruscar</h1>
    <p>Live Sound Sensor Reading</p>
    <p>Sound Level:
)=====");

String homePagePart2 = F(R"=====(
    </p>
    <p>Relative sound activity (ADC range)</p>
</body>
</html>
)=====");
