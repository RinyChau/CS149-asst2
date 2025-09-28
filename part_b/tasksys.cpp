#include "tasksys.h"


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
    for (int i = 0; i < num_total_tasks; i++) {
        runnable->runTask(i, num_total_tasks);
    }

    return 0;
}

void TaskSystemSerial::sync() {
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
    // NOTE: CS149 students are not expected to implement TaskSystemParallelSpawn in Part B.
}

TaskSystemParallelSpawn::~TaskSystemParallelSpawn() {}

void TaskSystemParallelSpawn::run(IRunnable* runnable, int num_total_tasks) {
    // NOTE: CS149 students are not expected to implement TaskSystemParallelSpawn in Part B.
    for (int i = 0; i < num_total_tasks; i++) {
        runnable->runTask(i, num_total_tasks);
    }
}

TaskID TaskSystemParallelSpawn::runAsyncWithDeps(IRunnable* runnable, int num_total_tasks,
                                                 const std::vector<TaskID>& deps) {
    // NOTE: CS149 students are not expected to implement TaskSystemParallelSpawn in Part B.
    for (int i = 0; i < num_total_tasks; i++) {
        runnable->runTask(i, num_total_tasks);
    }

    return 0;
}

void TaskSystemParallelSpawn::sync() {
    // NOTE: CS149 students are not expected to implement TaskSystemParallelSpawn in Part B.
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
    // NOTE: CS149 students are not expected to implement TaskSystemParallelThreadPoolSpinning in Part B.
}

TaskSystemParallelThreadPoolSpinning::~TaskSystemParallelThreadPoolSpinning() {}

void TaskSystemParallelThreadPoolSpinning::run(IRunnable* runnable, int num_total_tasks) {
    // NOTE: CS149 students are not expected to implement TaskSystemParallelThreadPoolSpinning in Part B.
    for (int i = 0; i < num_total_tasks; i++) {
        runnable->runTask(i, num_total_tasks);
    }
}

TaskID TaskSystemParallelThreadPoolSpinning::runAsyncWithDeps(IRunnable* runnable, int num_total_tasks,
                                                              const std::vector<TaskID>& deps) {
    // NOTE: CS149 students are not expected to implement TaskSystemParallelThreadPoolSpinning in Part B.
    for (int i = 0; i < num_total_tasks; i++) {
        runnable->runTask(i, num_total_tasks);
    }

    return 0;
}

void TaskSystemParallelThreadPoolSpinning::sync() {
    // NOTE: CS149 students are not expected to implement TaskSystemParallelThreadPoolSpinning in Part B.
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
    task_id = 0;
    completed_count = 0;
    stop = false;
    syn = false;
    this->num_threads = num_threads;

    for(int i=0;i<num_threads;i++){
        this->workers.emplace_back(&TaskSystemParallelThreadPoolSleeping::thread_run, this);
    }
}

TaskSystemParallelThreadPoolSleeping::~TaskSystemParallelThreadPoolSleeping() {
    //
    // TODO: CS149 student implementations may decide to perform cleanup
    // operations (such as thread pool shutdown construction) here.
    // Implementations are free to add new class member variables
    // (requiring changes to tasksys.h).
    //
    // sync();
    // printf("start to stop.\n");
    {
        std::unique_lock<std::mutex> lk(mutex);
        stop = true;
    }
    // printf("notify thread to break\n");
    cond_var.notify_all();

    for(int i=0;i<num_threads;i++){
        workers[i].join();
        // printf("joined from thread %d \n", i);
    }
    workers.clear();
    // printf("TaskSystemParallelThreadPoolSleeping\n");


}

void TaskSystemParallelThreadPoolSleeping::run(IRunnable* runnable, int num_total_tasks) {


    //
    // TODO: CS149 students will modify the implementation of this
    // method in Parts A and B.  The implementation provided below runs all
    // tasks sequentially on the calling thread.
    //

    std::vector<TaskID> deps;
    runAsyncWithDeps(runnable, num_total_tasks, deps);
    sync();
}

Task::Task(IRunnable* runnable, int task_id, int total, std::unordered_set<TaskID> deps){
    this->runnable = runnable;
    this->deps = deps;
    this->task_id = task_id;
    this->total = total;
    sub_task_id = 0;
    completed_count = 0;

}

void TaskSystemParallelThreadPoolSleeping::thread_run(){
    while(true){
        Task* current_task;
        int sub_id;
        {
            std::unique_lock<std::mutex> lk(mutex);
            cond_var.wait(lk, [this]{
                return !current_tasks.empty() || stop;
            });
            // printf("wake up\n");

            // 完成后可以退出。
            if(stop) {
                break;
            }

            // 取出任务，当前线程就负责循环做这个任务。
            current_task = current_tasks.front();
            {
                // 在这里使用这个锁，是为了提高特定情况的效率：“每个任务都只重复一次，并且每个任务运行时间还特别场，那么可以快速将任务从队列中移除，而不是所有”
                std::unique_lock<std::mutex> lk(current_task->sub_mutex);
                sub_id = current_task->sub_task_id++;
                if(sub_id>=current_task->total){
                    continue;
                }
                if(sub_id==current_task->total-1){
                    // 领取最后一个任务，需要将任务从queue里抽离。
                    current_tasks.pop();
                }
            }
            // printf("sub_id:%d\n", sub_id);

        }

        int sub_total_task = current_task->total;

        while(true){
            // printf("running %d \n", sub_id);
            // 运行任务
            current_task->runnable->runTask(sub_id, current_task->total);
            // 领取新的任务，为了避免更新完成次数，导致task被delete，所以提前
            int next_sub_id;
            {
                std::unique_lock<std::mutex> lk(current_task->sub_mutex);
                next_sub_id = current_task->sub_task_id++;
            }
            // printf("next_sub_id:%d\n", next_sub_id);
            if(next_sub_id==sub_total_task-1){
                std::unique_lock<std::mutex> lk(mutex);
                current_tasks.pop();
            }

            int sub_complted_count = current_task->completed_count.fetch_add(1);
            // printf("sub_complted_count:%d\n", sub_complted_count );
            std::vector<Task*> ready_tasks;
            if(sub_complted_count == current_task->total-1){
                // 最后一个完成的，负责处理waiting_tasks的任务，并且提取就绪的任务。
                {
                    int current_task_id = current_task->task_id;
                    std::unique_lock<std::mutex> lk(waiting_mutex);
                    completed_ids.insert(current_task_id);
                    auto& tasks = waiting_tasks[current_task_id];
                    for(auto task:tasks){
                        task->deps.erase(current_task_id);
                        if(task->deps.empty()){
                            ready_tasks.push_back(task);
                        }
                    }
                    tasks.clear();
                }
                // 判断当前任务是否需要同步，并且判断是否是最后一个任务，如果是就通知。
                {
                    std::unique_lock<std::mutex> lk(mutex);
                    completed_count++;
                    if(syn && task_id == completed_count){
                        syn_cond_var.notify_one();
                    }
                }

            }
            // 将就绪的任务加入当前任务里。
            if(!ready_tasks.empty()){
                std::unique_lock<std::mutex> lk(mutex);
                for(auto task: ready_tasks){
                    current_tasks.push(task);
                }
                cond_var.notify_all();
            }
            // todo 这里可能需要做一些清理操作，因为已经完成了这个任务相关的内容。
            if(sub_complted_count == current_task->total-1){
                delete current_task;
                break;
            }
            if(next_sub_id>=sub_total_task) break;
            sub_id = next_sub_id;
        }
        
    }
}

TaskID TaskSystemParallelThreadPoolSleeping::runAsyncWithDeps(IRunnable* runnable, int num_total_tasks,
                                                    const std::vector<TaskID>& deps) {


    //
    // TODO: CS149 students will implement this method in Part B.
    //
    std::unordered_set<TaskID> dep_set;
    {
        std::unique_lock<std::mutex> lk(waiting_mutex);
        // 找出依赖但是没有完成的任务。
        for(TaskID task_id:deps){
            if(completed_ids.find(task_id)==completed_ids.end()){
                dep_set.insert(task_id);
            }
        }
        // 将当前任务添加到他所依赖的任务里。
        if(!dep_set.empty()){
            Task* task = new Task(runnable, task_id, num_total_tasks, dep_set);
            for(int task_id: dep_set){
                auto& dep_tasks = waiting_tasks[task_id];
                dep_tasks.insert(task);
            }
        }
    }
    if(dep_set.empty()){
        std::unique_lock<std::mutex> lk(mutex);
        Task* task = new Task(runnable, task_id, num_total_tasks, dep_set);
        current_tasks.push(task);
    }
    cond_var.notify_all();
    // printf("task_id: %d\n",task_id);
    return task_id++;
}

void TaskSystemParallelThreadPoolSleeping::sync() {

    //
    // TODO: CS149 students will modify the implementation of this method in Part B.
    //

    // 等待在这个命令之前提交的所有任务执行完成。
    std::unique_lock<std::mutex> lk(mutex);
    syn = true;
    syn_cond_var.wait(lk, [this]{
        return completed_count == task_id;
    });
    syn = false;
    // printf("finished sync\n");
    return;
}
