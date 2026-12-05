
// ReSharper disable once CppMissingIncludeGuard
#ifndef VIS_MANAGER_HPP
	#error You shouldn't be including this file directly
#endif

template < CVisualizationType type_t, class ... args_t >
	requires CVisOnCreateArgsMatch< type_t, args_t ... >
type_t* UVisManager::CreateVisualization( args_t && ... args ) const
{
	const auto Vis = CastChecked< type_t >( CreateVisualization_Internal( type_t::StaticClass( ) ) );

	Vis->OnCreate( std::forward< args_t >( args ) ... );

	return Vis;
}

template < CVisualizationType type_t, class ... args_t >
	requires CVisOnCreateArgsMatch< type_t, args_t ... >
type_t* UVisManager::CreateVisualization( const TSubclassOf< type_t > &VisType, args_t && ... args ) const
{
	const auto Vis = CastChecked< type_t >( CreateVisualization_Internal( VisType.Get( ) ) );

	Vis->OnCreate( std::forward< args_t >( args ) ... );

	return Vis;
}

template < CVisualizationType type_t, class ... args_t >
	requires CVisOnCreateArgsMatch< type_t, args_t ... >
type_t* UVisManager::CreateVisualization( const UClass *VisType, args_t && ... args ) const
{
	const auto Vis = CastChecked< type_t >( CreateVisualization_Internal( VisType ) );

	Vis->OnCreate( std::forward< args_t >( args ) ... );

	return Vis;
}

template < CVisualizationType type_t, class ... args_t >
	requires CVisOnCreateArgsMatch< type_t, args_t ... >
type_t* UVisManager::StartVisualization( args_t && ... args )
{
	const auto Vis = CreateVisualization< type_t >( std::forward< args_t >( args ) ...  );

	QueueVisualization( Vis );

	return Vis;
}

template < CVisualizationType type_t, class ... args_t >
	requires CVisOnCreateArgsMatch< type_t, args_t ... >
type_t* UVisManager::StartVisualization( const TSubclassOf< type_t > &VisType, args_t && ... args )
{
	const auto Vis = CreateVisualization< type_t >( VisType, std::forward< args_t >( args ) ...  );

	QueueVisualization( Vis );

	return Vis;
}

template < CVisualizationType type_t, class ... args_t >
	requires CVisOnCreateArgsMatch< type_t, args_t ... >
type_t* UVisManager::StartVisualization( const UClass *VisType, args_t && ... args )
{
	const auto Vis = CreateVisualization< type_t >( VisType, std::forward< args_t >( args ) ...  );

	QueueVisualization( Vis );

	return Vis;
}