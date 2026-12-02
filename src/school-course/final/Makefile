ROOT := $(abspath ../../..)
XMAKE ?= xmake

.PHONY: all test demo clean

all:
	cd $(ROOT) && $(XMAKE) build school-course-final-center
	cd $(ROOT) && $(XMAKE) build school-course-final-node

test: all
	cd $(ROOT) && $(XMAKE) build school-course-final-test
	cd $(ROOT) && $(XMAKE) run school-course-final-test
	cd $(ROOT) && $(XMAKE) run school-course-final-demo

demo: all
	cd $(ROOT) && $(XMAKE) run school-course-final-demo

clean:
	cd $(ROOT) && $(XMAKE) clean 'school-course-final-*'
