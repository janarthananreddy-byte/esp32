package com.ridedial.di

import com.ridedial.navigation.NavigationRelay
import com.ridedial.navigation.NavigationRelayImpl
import dagger.Binds
import dagger.Module
import dagger.hilt.InstallIn
import dagger.hilt.components.SingletonComponent
import javax.inject.Singleton

@Module
@InstallIn(SingletonComponent::class)
abstract class BindingsModule {

    @Binds
    @Singleton
    abstract fun bindNavigationRelay(impl: NavigationRelayImpl): NavigationRelay
}
