# README #

This README would normally document whatever steps are necessary to get your application up and running.

### What is this repository for? ###

* This is for getting basic communications of the Pi and LX-1
* [Learn Markdown](https://bitbucket.org/tutorials/markdowndemo)

### How do I get set up? ###

* CMakeLists should have each build set up (you may have to change the PATHS on opencv)
* receiverInterface will be the code that runs on the laptop
* PiCodes houses the code for the Pis to send to, We can specify the port communications (default is 4097)

### Implementation Method ###

* First run the server on the Pi, it's important to start this first to avoid any socket issues
* For now, run the command ./compPiece <Pi's IP> 4097(port Number) to start the Laptop receiver, tomorrow we'll update to automatically fill in the blanks from the output of the Pi (through a server)
* The Socket is a threaded receiver, so as long as you have two different ip/port combos running in parralel, there shouldn't be a problem.

### Rough Benchmarks ###

* Around 1.5 sec latency
* Around 6-10 FPS
* 640x480 resolution
* Stable

### Current Plans for Features ###

* Adding automatic address finding to connect the Pis and LX-1 easier
* For LX-1 to have two concurrent streams
