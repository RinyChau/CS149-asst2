#include "tasksys.h"
#include <stdio.h>
#include <iostream>
#include <chrono> // For std::chrono::seconds, milliseconds, etc.


IRunnable::~IRunnable() {}

ITaskSystem::ITaskSystem(int num_threads) {}
ITaskSystem::~ITaskSystem() {}

/*
 * ================================================================
 * Serial task system implementation
 * ================================================================
 */

const char* TaskSystemSerial::name() {
    return "Serial";
}

TaskSystemSerial::TaskSystemSerial(int num_threads): ITaskSystem(num_threads) {
}

TaskSystemSerial::~TaskSystemSerial() {}

void TaskSystemSerial::run(IRunnable* runnable, int num_total_tasks) {
    for (int i = 0; i < num_total_tasks; i++) {
        runnable->runTask(i, num_total_tasks);
    }
}

TaskID TaskSystemSerial::runAsyncWithDeps(IRunnable* runnable, int num_total_tasks,
                                          const std::vector<TaskID>& deps) {
    // You do not need to implement this method.
    return 0;
}

void TaskSystemSerial::sync() {
    // You do not need to implement this method.
    return;
}

/*
 * ================================================================
 * Parallel Task System Implementation
 * ================================================================
 */

const char* TaskSystemParallelSpawn::name() {
    return "Parallel + Always Spawn";
}

TaskSystemParallelSpawn::TaskSystemParallelSpawn(int num_threads): ITaskSystem(num_threads) {
    //
    // TODO: CS149 student implementations may decide to perform setup
    // operations (such as thread pool construction) here.
    // Implementations are free to add new class member variables
    // (requiring changes to tasksys.h).
    //
    this->num_threads = num_threads;
}

TaskSystemParallelSpawn::~TaskSystemParallelSpawn() {}

void TaskSystemParallelSpawn::thread_run(IRunnable* runnable, int num_total_tasks){
    int i = task_id.fetch_add(1);
    while(i<num_total_tasks){
        runnable->runTask(i, num_total_tasks);
        i = task_id.fetch_add(1);
    }
}

void TaskSystemParallelSpawn::run(IRunnable* runnable, int num_total_tasks) {


    //
    // TODO: CS149 students will modify the implementation of this
    // method in Part A.  The implementation provided below runs all
    // tasks sequentially on the calling thread.
    //
    task_id=0;
    std::vector<std::thread> workers;
    for(int i=0;i<num_threads;i++){
        workers.emplace_back(&TaskSystemParallelSpawn::thread_run, this, runnable, num_total_tasks);
    }
    for(int i=0;i<num_threads;i++){
        workers[i].join();
    }
}

TaskID TaskSystemParallelSpawn::runAsyncWithDeps(IRunnable* runnable, int num_total_tasks,
                                                 const std::vector<TaskID>& deps) {
    // You do not need to implement this method.
    return 0;
}

void TaskSystemParallelSpawn::sync() {
    // You do not need to implement this method.
    return;
}

/*
 * ================================================================
 * Parallel Thread Pool Spinning Task System Implementation
 * ================================================================
 */

const char* TaskSystemParallelThreadPoolSpinning::name() {
    return "Parallel + Thread Pool + Spin";
}

TaskSystemParallelThreadPoolSpinning::TaskSystemParallelThreadPoolSpinning(int num_threads): ITaskSystem(num_threads) {
    //
    // TODO: CS149 student implementations may decide to perform setup
    // operations (such as thread pool construction) here.
    // Implementations are free to add new class member variables
    // (requiring changes to tasksys.h).
    //
    this->num_threads = num_threads;
    completed_counter.store(0);
    current_task_id.store(-1);
    task_count.store(0);
    runnable.store(nullptr);


    stop.store(false);
    for(int i=0;i<num_threads;i++){
        this->workers.emplace_back(&TaskSystemParallelThreadPoolSpinning::thread_run, this);
    }

}

TaskSystemParallelThreadPoolSpinning::~TaskSystemParallelThreadPoolSpinning() {
    stop.store(true);
    for(int i=0;i<num_threads;i++){
        workers[i].join();
    }
}

void TaskSystemParallelThreadPoolSpinning::thread_run() {
    while(!stop.load()){
        int task_id = this->current_task_id.load();
        int current_task_count = task_count.load();
        
        if(task_id<0 || task_id >= current_task_count){
            std::this_thread::yield();
            continue;
        }

        int i = this->current_task_id.fetch_add(1);
        if(i>=current_task_count) continue;

        this->runnable.load()->runTask(i, current_task_count);
        completed_counter++;
        // std::cout<< completed_counter<<std::endl;
    }
}

void TaskSystemParallelThreadPoolSpinning::run(IRunnable* runnable, int num_total_tasks) {


    //
    // TODO: CS149 students will modify the implementation of this
    // method in Part A.  The implementation provided below runs all
    // tasks sequentially on the calling thread.
    //
    this->runnable.store(runnable);
    this->task_count.store(num_total_tasks);
    completed_counter.store(0);

    current_task_id.store(0);

    while(completed_counter.load()<task_count.load()){
        std::this_thread::yield();
    }    

    current_task_id.store(-1);
    completed_counter.store(0);
    this->task_count.store(0);
    this->runnable.store(nullptr);

    // for (int i = 0; i < num_total_tasks; i++) {
    //     runnable->runTask(i, num_total_tasks);
    // }
}

TaskID TaskSystemParallelThreadPoolSpinning::runAsyncWithDeps(IRunnable* runnable, int num_total_tasks,
                                                              const std::vector<TaskID>& deps) {
    // You do not need to implement this method.
    return 0;
}

void TaskSystemParallelThreadPoolSpinning::sync() {
    // You do not need to implement this method.
    return;
}

/*
 * ================================================================
 * Parallel Thread Pool Sleeping Task System Implementation
 * ================================================================
 */

const char* TaskSystemParallelThreadPoolSleeping::name() {
    return "Parallel + Thread Pool + Sleep";
}

TaskSystemParallelThreadPoolSleeping::TaskSystemParallelThreadPoolSleeping(int num_threads): ITaskSystem(num_threads) {
    //
    // TODO: CS149 student implementations may decide to perform setup
    // operations (such as thread pool construction) here.
    // Implementations are free to add new class member variables
    // (requiring changes to tasksys.h).
    //

    this->num_threads = num_threads;
    completed_count = 0;
    task_id = -1;
    task_count = 0;
    runnable = nullptr;
    stop = false;
    for(int i=0;i<num_threads;i++){
        this->workers.emplace_back(&TaskSystemParallelThreadPoolSleeping::thread_run, this);
    }
    
}

void TaskSystemParallelThreadPoolSleeping::thread_run(){
    // int task_id = this->current_task_id.load();
    // int current_task_count = task_count.load();
    while(true){
        int current_task_id, current_task_count;
        {
            std::unique_lock<std::mutex> lk(start_mutex);
            cond_var.wait(lk, [this]{return (task_id>=0 && task_id<task_count) || stop;});
            if(stop) break;
            current_task_id = task_id++;
            current_task_count = task_count;
        }

        while(current_task_id>=0 && current_task_id<current_task_count){
            bool done = false;
            runnable->runTask(current_task_id, current_task_count);
            {
                std::lock_guard<std::mutex> lg(done_mutex);
                // std::cout<< "task_id: " << current_task_id<< ", count: " << current_task_count << std::endl;  
                completed_count++;
                // std::cout<< "completed_count" <<completed_count<<std::endl;
                if(completed_count == current_task_count){
                    // std::cout << "finished";
                    done = true;
                }
            }
            if(done) main_cond_var.notify_one();
            // break;
            {
                std::unique_lock<std::mutex> lk(start_mutex);
                if(task_id>=0 && task_id<current_task_count){
                    current_task_id = task_id++;
                }
                else{
                    current_task_id = task_id;
                }
            }
        }
        
        // std::cout << i << std::endl;
        // std::this_thread::sleep_for(std::chrono::milliseconds(1));
        

        
        // std::cout<<"task_id: "<<i<<"*****completed_counter:"<<completed_counter.load()<<std::endl;
        // std::cout<< completed_counter<<std::endl;
    }
}

TaskSystemParallelThreadPoolSleeping::~TaskSystemParallelThreadPoolSleeping() {
    //
    // TODO: CS149 student implementations may decide to perform cleanup
    // operations (such as thread pool shutdown construction) here.
    // Implementations are free to add new class member variables
    // (requiring changes to tasksys.h).
    //
    {
        std::lock_guard<std::mutex> lg(start_mutex);
        stop = true;
    }
    cond_var.notify_all();
    
    for(int i=0;i<num_threads;i++){
        workers[i].join();
    }
    workers.clear();
}

void TaskSystemParallelThreadPoolSleeping::run(IRunnable* runnable, int num_total_tasks) {


    //
    // TODO: CS149 students will modify the implementation of this
    // method in Parts A and B.  The implementation provided below runs all
    // tasks sequentially on the calling thread.
    //
    
    {
        std::lock_guard<std::mutex> lg(start_mutex);
        this->runnable = runnable;
        task_count = num_total_tasks;
        completed_count = 0;
        task_id = 0;
        cond_var.notify_all();
    }
    

    std::unique_lock<std::mutex> lk(done_mutex);
    main_cond_var.wait(lk, [this]{return completed_count >= task_count;});

    {
        std::lock_guard<std::mutex> lg(start_mutex);
        task_id = -1;
        task_count = 0;
        completed_count = 0;
        this->runnable = nullptr;

    }
}

TaskID TaskSystemParallelThreadPoolSleeping::runAsyncWithDeps(IRunnable* runnable, int num_total_tasks,
                                                    const std::vector<TaskID>& deps) {


    //
    // TODO: CS149 students will implement this method in Part B.
    //

    return 0;
}

void TaskSystemParallelThreadPoolSleeping::sync() {

    //
    // TODO: CS149 students will modify the implementation of this method in Part B.
    //

    return;
}
