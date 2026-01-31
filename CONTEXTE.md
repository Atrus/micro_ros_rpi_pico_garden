


## Ma diode ne fonctionne pas. Chercher pourquoi.

## Basé sur le projet exemple /home/prune/micro_ros_ws/src/micro_ros_raspberrypi_pico_sdk




Je travaille sur un projet qui consiste à faire tourner un publisher sur un Rpi Pico et à recevoir les informations sur mon pc Ubuntu.


1° Compilation de l'exemple pour olbtenir le .uf2 à uploader sur le pico :




    cd /home/prune/micro_ros_ws/src/micro_ros_raspberrypi_pico_sdk/build cmake .. && make -j4

    Copie de : /home/prune/micro_ros_ws/src/micro_ros_raspberrypi_pico_sdk/build/pico_micro_ros_example.uf2



2° Faire tourner le test :

    ls -lisa /dev/ttyACM0
    sudo chmod a+rw /dev/ttyACM0

    source /opt/ros/rolling/setup.bash
    source ~/ros2_agent_ws/install/local_setup.bash
    ros2 run micro_ros_agent micro_ros_agent serial --dev /dev/ttyACM0
    ros2 topic list
    ros2 topic echo /pico_counter



=====================

Pour réinitialiser le Pico et avoir accès au terminal micro-python :


Je mets le RPI en Mass Storage en bootant avec le bouton enfoncé.
J'y copie https://micropython.org/download/RPI_PICO2_W/ version W pour Wlan
/home/prune/Desktop/Projets en cours/Bidouille/RPI_PICO_W-20251209-v1.27.0.uf2
/dev/ttyACM0 apparait
sudo chmod a+rw /dev/ttyACM0
J'ai accès au terminal python dans thonny (stop/restart si nécessaire)
Je run /home/prune/Desktop/Projets en cours/Bidouille/Wlan_on_pico.py


==========================

Il faut réinstaller à chaque fois ? 

cd ~/micro_ros_ws/src/
colcon build

source ~/micro_ros_ws/install/local_setup.bash


