package com.ridedial.data.local

import androidx.room.Database
import androidx.room.RoomDatabase

@Database(
    entities = [RideEntity::class, RidePointEntity::class],
    version = 1,
    exportSchema = false,
)
abstract class RideDialDatabase : RoomDatabase() {
    abstract fun rideDao(): RideDao

    companion object {
        const val DATABASE_NAME = "ridedial.db"
    }
}
