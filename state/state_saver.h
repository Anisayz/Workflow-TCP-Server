#ifndef STATE_SAVER_H
#define STATE_SAVER_H

 
void state_saver_save_users   (void);
void state_saver_save_teams   (void);
void state_saver_save_tasks   (void);
void state_saver_save_messages(void);
void state_saver_save_all     (void);   

 
void state_saver_set_data_dir(const char *dir);

#endif /* STATE_SAVER_H */