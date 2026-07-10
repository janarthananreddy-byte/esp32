package com.ridedial.di

import android.content.Context
import androidx.room.Room
import com.ridedial.data.local.RideDao
import com.ridedial.data.local.RideDialDatabase
import dagger.Module
import dagger.Provides
import dagger.hilt.InstallIn
import dagger.hilt.android.qualifiers.ApplicationContext
import dagger.hilt.components.SingletonComponent
import javax.inject.Singleton

@Module
@InstallIn(SingletonComponent::class)
object DatabaseModule {

    @Provides
    @Singleton
    fun provideRideDialDatabase(@ApplicationContext context: Context): RideDialDatabase =
        Room.databaseBuilder(context, RideDialDatabase::class.java, RideDialDatabase.DATABASE_NAME).build()

    @Provides
    fun provideRideDao(database: RideDialDatabase): RideDao = database.rideDao()
}
