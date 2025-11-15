# include <Siv3D.hpp>
using namespace s3d;
const CSV csv1{ U"example/csv/mapdeta01.csv" };
const CSV csv2{ U"example/csv/mapdeta02.csv" };
const CSV csv3{ U"example/csv/mapdeta03.csv" };
const CSV csv4{ U"example/csv/mapdeta04.csv" };
const CSV csv1Hit{ U"example/csv/mapdeta01hit.csv" };
const CSV csvExample{ U"example/csv/mapdetaExample.csv" };




int32 MapHeight = csv1Hit.rows();
int32 MapWidth = csv1Hit.columns(0);

int32 score = 0;
int32 Sincount = 0;
int32 scene = 0;

int32 mapdata = 2;

int32 muteki = 0;
int32 katacount = 0;
int32 mukadecount = 0;


static bool Button(const Rect& rect, const Font& font, const String& text)
{


	const RoundRect roundRect = rect.rounded(6);

	// 影と背景を描く
	roundRect
		.drawShadow(Vec2{ 2, 2 }, 12, 0)
		.draw(ColorF{ 0.9, 0.8, 0.6 });

	// 枠を描く
	rect.stretched(-3).rounded(3)
		.drawFrame(2, ColorF{ 0.4, 0.3, 0.2 });

	// テキストを描く
	font(text).drawAt(40, rect.center(), ColorF{ 0.4, 0.3, 0.2 });

	// ボタンが押されたら true を返す
	return rect.leftClicked();

}

Circle bariahantei;
bool bariaing = false;

struct EnemyAttackResult
{
	Vec2 knockback = Vec2::Zero();
	int32 damageToPlayer = 0;
};

struct Bullet
{
	Texture plyfram{ U"example/image/frame.png" };
	Circle shape;
	Vec2 velocity;

	void update(double deltaTime)
	{
		shape.center += (velocity * deltaTime);
	}

	void draw() const
	{
		plyfram.resized(30,30).draw(shape.center);
	}
};

// プレイヤークラス
struct Player
{

	RectF rect{ 400, 530, 30, 10 };
	Texture imomusi1{ U"example/image/imomusi1.png" };
	Texture imomusi2{ U"example/image/imomusi2.png" };
	Texture imomusi3{ U"example/image/imomusi3.png" };

	Texture plybaria{ U"example/image/baria.png" };

	Audio attake{ Audio::Stream, U"example/sound/がぶっ.wav" };




	int32 playerHPMax = 100;
	int32 playerHP = playerHPMax;

	// --- 攻撃関連のステータス
	Quad attackHitbox;
	bool isAttacking = false;
	bool isAiming = false;
	int32 playerbiger;
	Stopwatch attackTimer{ StartImmediately::Yes };
	Array<int32> hitEnemies;
	const double attackDuration = 0.0;
	const double attackCooldown = 3.0;
	double outerRadius;
	int32 baria = 0;
	Stopwatch bariaTimer;
	int32 bariacount = 0;
	const int32 katasinka = 10;
	Array<Bullet> bullets; // ★ 弾丸の「群れ」を管理する配列
	Stopwatch bulletCooldown{ StartImmediately::Yes };
	



	void update(double deltaTime, const Vec2& aimPos_world)
	{
		const double speed = (deltaTime * 200.0);
		bariaTimer.start();
		

		if (KeyX.down() && bariaTimer.sF() >= 8.0 && katacount >= katasinka) {
			bariaTimer.restart();
			bariacount = 300;
		}



		--muteki;
		if (bariacount > 0) {
			--bariacount;
			bariaing = true;
		}
		else bariaing = false;

		if (KeyC.down() && bulletCooldown.sF() >= 1.0 && mukadecount >= katasinka)
		{
			// --- 新しい弾を、一発、生成する ---
			Bullet newBullet;

			// １．発射位置
			newBullet.shape.setPos(rect.center());
			newBullet.shape.setR(15); // 半径

			// ２．発射方向
			const Vec2 direction = (aimPos_world - rect.center()).normalized();
			const double bulletSpeed = 500.0;
			newBullet.velocity = direction * bulletSpeed;

			// ３．生成した弾を、「群れ」に追加する
			bullets << newBullet;

			// ４．クールダウンをリセット
			bulletCooldown.restart();
		}

		// --- 全ての弾を、更新する ---
		for (auto& bullet : bullets)
		{
			bullet.update(deltaTime);
		}

		// --- 画面外に出た弾を、消去する ---
		bullets.remove_if([](const Bullet& b) {
			return (not RectF{ 0, 0, (MapWidth * 36.0), (MapHeight * 36.0) }.intersects(b.shape));
		});

		

		//if (mapdata == 1) {
		playerbiger = score / 10;

		//進化
		if (playerbiger >= 30 && playerbiger <= 100) {
			rect.w = playerbiger;
			
			if (katacount > katasinka) {
				rect.h = playerbiger / 2;
			}
			else if (katacount <= katasinka) {
				rect.h = playerbiger/2;
			}
			
			if (playerHPMax >= 500) {
				playerHPMax = 500;
			}
			playerHPMax = score / 10 + 100;
		}

		{
			if (KeyW.pressed()) { rect.y -= speed; }
			if (KeyS.pressed()) { rect.y += speed; }
			if (KeyA.pressed()) { rect.x -= speed; }
			if (KeyD.pressed()) { rect.x += speed; }
		}

		// --- ２．次に、「押し返し」処理を行う ---

		// プレイヤーの矩形の四隅のグリッド座標を計算
		const Point gridPoints[] = {
			rect.tl().asPoint() / 36,
			rect.tr().asPoint() / 36,
			rect.bl().asPoint() / 36,
			rect.br().asPoint() / 36,
		};

		// 四隅のそれぞれをチェック
		for (const auto& point : gridPoints)
		{
			// チェックする座標が、マップの範囲外なら、何もしない
			if ((point.y < 0) || (point.y >= MapHeight) || (point.x < 0) || (point.x >= MapWidth))
			{
				continue;
			}

			// もし、当たり判定マップ（csv1Hit）の、その座標が「壁（1）」なら
			if (Parse<int32>(csv1Hit[point.y][point.x]) == 1)
			{


				// プレイヤーの中心と、衝突したタイルの中心を計算
				const Vec2 playerCenter = rect.center();
				const RectF wallTile = RectF{ point * 36, 36, 36 };
				const Vec2 wallCenter = wallTile.center();

				// プレイヤーが、タイルの中心から、どの方向にどれだけめり込んでいるかを計算
				const Vec2 penetration = (playerCenter - wallCenter);


				if (Abs(penetration.x) > Abs(penetration.y))
				{
					// X方向の押し返し
					if (penetration.x > 0) // 右からめり込んでいる
					{
						rect.x = wallTile.rightX();
					}
					else // 左からめり込んでいる
					{
						rect.x = wallTile.x - rect.w;
					}
				}
				else
				{
					// Y方向の押し返し
					if (penetration.y > 0) // 下からめり込んでいる
					{
						rect.y = wallTile.bottomY();
					}
					else // 上からめり込んでいる
					{
						rect.y = wallTile.y - rect.h;
					}
				}
			}
		}

		// --- ３．最後に、念のため、マップの外に完全に出ないようにクランプする ---
		rect.x = Clamp(rect.x, 0.0, (MapWidth * 36.0) - rect.w);
		rect.y = Clamp(rect.y, 0.0, (MapHeight * 36.0) - rect.h);



		bariahantei = { rect.center(),rect.h / 2 };




		if (isAttacking)
		{
			// 攻撃中なら、タイマーをチェック
			if (attackTimer.sF() >= attackDuration)
			{
				// 持続時間が過ぎたら、攻撃終了
				isAttacking = false;
			}
		}
		else // 通常時
		{
			if (attackTimer.sF() >= attackCooldown)
			{
				if (KeyZ.down()) {
					isAiming = (not isAiming);

				}
				if (isAiming) {
					if (MouseL.down())
					{
						attake.playOneShot();
						// 攻撃開始！
						isAttacking = true;
						attackTimer.restart();
						hitEnemies.clear();
						isAiming = false;
					}
				}



			}
		}
		// --- 攻撃判定（Quad）の計算 ---
		// 攻撃中かどうかに関わらず、常に「狙い」は計算し続ける
		{

			const Vec2 startPos = rect.center();
			const Vec2 direction = (aimPos_world - startPos).normalized_or(Vec2::Up());

			// 台形の頂点を計算

			const double innerRadius = 20.0;
			outerRadius = playerHPMax; // これが最大射程になる
			const double angle = ToRadians(30); // 開き具合を少し狭めてみる

			const Vec2 p1 = startPos + (direction.rotated(-angle) * innerRadius);
			const Vec2 p2 = startPos + (direction.rotated(angle) * innerRadius);
			const Vec2 p3 = startPos + (direction.rotated(angle) * outerRadius);
			const Vec2 p4 = startPos + (direction.rotated(-angle) * outerRadius);

			// 計算した頂点で、メンバー変数の attackHitbox を更新
			attackHitbox = Quad{ p1, p2, p3, p4 };
		}

	}



	void draw() const
	{
		//rect.draw();
		if (muteki % 30 <= katasinka) {
			if (mukadecount < 10) {
				if (katacount < 10) {
					imomusi1.resized(rect.w, rect.h).draw(rect.pos);
				}
				if (katacount >= katasinka) {
					imomusi2.resized(rect.w, rect.h).draw(rect.pos);
				}
			}
			else if (mukadecount >= 10) {
				imomusi3.resized(rect.w, rect.h).draw(rect.pos);
			}
			
		}
		if (bariaing == true) {
			plybaria.resized(rect.w+30,rect.h+30).draw(rect.x-10,rect.y-20);
		}

		if (isAttacking)
		{
			// 攻撃中なら、ハッキリした色で描く
			attackHitbox.draw(ColorF{ 1.0, 0.5, 0.0, 0.8 });
		}
		else if (isAiming) // 新しい条件を追加
		{
			// 攻撃中でなく、かつ、「予告モード」がONの時だけ
			// 予告線として薄い色で描く
			attackHitbox.draw(ColorF{ 0.8, 0.8, 1.0, 0.4 });
		}
		for (const auto& bullet : bullets)
		{
			bullet.draw();
		}
	}
};
struct Enemy
{
	Texture ari{ U"example/image/ari.png" };
	Texture mukade{ U"example/image/mukade.png" };
	Texture esa01{ U"example/image/esa01.png" };
	Texture enbaria{ U"example/image/baria.png" };
	Texture enyfram{ U"example/image/frame.png" };
	Texture boss{ U"example/image/boss.png" };
	Array<Circle> circles;
	const int32 EnemyMax = 50;
	Array<int32> EnemyHP;
	Array<int32> Enemykind;
	Array<int32> Enemymovekind;
	Array<int32> Enemymuteki;
	Array<Stopwatch> moveDecisionTimers;
	Array<Stopwatch> skillDecisionTimers;
	Array<Stopwatch> skillhatudouTimers;

	Array<Circle>tekiframe;

	Circle bossen{ 500, 50, 100 };

	int32 bossCount = 0;

	Array<bool>Canfram;

	int32 mapkyara;
	// --- １つ目の関数：update ---
	EnemyAttackResult update(double deltatime, const RectF& playerRect)
	{
		
		EnemyAttackResult result;
		// ▼ 敵の生成 ▼
		if (mapdata == 1 || mapdata == 2) {
			if (circles.size() < EnemyMax)
			{
				if (mapdata == 1) {
					mapkyara = Random(0, 1);
				}
				if (mapdata == 2) {
					mapkyara = Random(0, 2);

				}


				const int32 newKind = mapkyara;


				const double mapPixelWidth = MapWidth * 36.0;
				const double mapPixelHeight = MapHeight * 36.0;
				// タイマーの準備はここで行う
				Stopwatch newTimer;
				Stopwatch hatudouTimer;
				const double randomSeconds = Random(0.0, 0.5);
				newTimer.set(SecondsF(randomSeconds));
				newTimer.start();

				hatudouTimer.set(SecondsF(0));

				Circle frame = {};


				moveDecisionTimers << newTimer; // タイマーの追加は一度だけ
				skillDecisionTimers << newTimer;
				skillhatudouTimers << hatudouTimer;
				tekiframe << frame;
				Canfram << false;
				if (newKind == 0) // 弱い敵
				{
					Enemymuteki << 0;
					circles << Circle{ Random(36.0, mapPixelWidth - 36.0), Random(36.0, mapPixelHeight - 36.0), 10 };
					EnemyHP << 10;
					Enemykind << 0;
					Enemymovekind << 0; // 弱い敵の移動方針の初期値
				}
				else
					if (mapdata == 1) {

						if (newKind == 1) // (newKind == 1) 強い敵
						{
							Enemymuteki << 0;
							circles << Circle{ Random(36.0, mapPixelWidth - 36.0), Random(36.0, mapPixelHeight - 36.0), 18 };
							EnemyHP << 50;
							Enemykind << 1;
							Enemymovekind << 500; // 強い敵の移動方針の初期値
						}
					}
					else

						if (mapdata == 2) {

							if (newKind == 2) // (newKind == 1) 強い敵
							{
								Enemymuteki << 0;
								circles << Circle{ Random(36.0, mapPixelWidth - 36.0), Random(36.0, mapPixelHeight - 36.0), 18 };
								EnemyHP << 150;
								Enemykind << 2;
								Enemymovekind << 500; // 強い敵の移動方針の初期値
							}
						}



			}
		}

		if (mapdata == 3 && bossCount == 0) {
			const int32 newKind = 3;


			const double mapPixelWidth = MapWidth * 36.0;
			const double mapPixelHeight = MapHeight * 36.0;
			// タイマーの準備はここで行う
			Stopwatch newTimer;
			Stopwatch hatudouTimer;
			const double randomSeconds = Random(0.0, 0.5);
			newTimer.set(SecondsF(randomSeconds));
			newTimer.start();

			hatudouTimer.set(SecondsF(0));

			Circle frame = {};


			moveDecisionTimers << newTimer; // タイマーの追加は一度だけ
			skillDecisionTimers << newTimer;
			skillhatudouTimers << hatudouTimer;
			tekiframe << frame;
			Canfram << false;

			Enemymuteki << 0;
			circles << bossen;
			EnemyHP << 1000;
			Enemykind << 3;
			Enemymovekind << 500; // 弱い敵の移動方針の初期値
			++bossCount;
		}



		// ▼ 敵の移動AI ▼
		for (int32 i = 0; i < circles.size(); ++i)
		{
			if (Enemykind[i] == 1) {
				if (Enemykind[i] == 1) {
					if (skillDecisionTimers[i].sF() >= 5.0) {
						Enemymuteki[i] = 100;
						skillDecisionTimers[i].restart();
					}
				}
				// --- １．索敵フェーズ ---


					// 敵ごとの視認範囲を定義
				const double sightRange = 100.0;

				// 敵の中心座標と、プレイヤーの中心座標を取得
				const Vec2 enemyPos = circles[i].center;
				const Vec2 playerPos = playerRect.center();

				// 敵とプレイヤーの距離を計算
				const double distance = enemyPos.distanceFrom(playerPos);

				// --- ２．行動決定フェーズ ---

				if (distance <= sightRange) // もし、視認範囲の内側にプレイヤーがいたら…
				{
					// 【追跡モード】

					// プレイヤーへの方向ベクトルを計算
					const Vec2 direction = (playerPos - enemyPos).normalized();

					// 敵ごとの移動速度を定義
					const double speed = (Enemykind[i] == 1) ? 1.2 : 0.8; // 強い敵は速く

					// 座標を更新
					circles[i].center += (direction * speed);
				}
				else // もし、視認範囲の外側にいたら…
				{
					// 【巡回モード】
					if (Enemykind[i] == 1)
					{
						if (moveDecisionTimers[i].sF() >= 0.5) {
							Enemymovekind[i] = Random(0, 1000);
							moveDecisionTimers[i].restart();
						}
						if (Enemymovekind[i] <= 500 && circles[i].x > 36.0) {
							circles[i].x -= 1.0;
						}
						else if (Enemymovekind[i] > 500 && circles[i].x < (MapWidth * 36 - 36.0)) {
							circles[i].x += 1.0;
						}
					}
				}
			}

			//敵２
			if (Enemykind[i] == 2) {

				// 敵ごとの視認範囲を定義
				const double sightRange = 200.0;

				// 敵の中心座標と、プレイヤーの中心座標を取得
				const Vec2 enemyPos = circles[i].center;
				const Vec2 playerPos = playerRect.center();

				// 敵とプレイヤーの距離を計算
				const double distance = enemyPos.distanceFrom(playerPos);

				// プレイヤーへの方向ベクトルを計算
				const Vec2 direction = (playerPos - enemyPos).normalized();

				// 敵ごとの移動速度を定義
				const double speed = (Enemykind[i] == 2) ? 1.2 : 0.8;

				// --- ２．行動決定フェーズ ---

				if (distance <= sightRange || Canfram[i] == true) // もし、視認範囲の内側にプレイヤーがいたら…
				{
					if (skillhatudouTimers[i].sF() == 0.0)
					{
						tekiframe[i] = {circles[i].center,10};
						skillhatudouTimers[i].start();
					}

						if (skillhatudouTimers[i].sF() >= 0.2)
						{
							tekiframe[i].center += (direction * speed);
							Canfram[i] = true;
						}
						if (skillhatudouTimers[i].sF() >= 3.0)
						{
							Canfram[i] = false;
						}



				}
				else // もし、視認範囲の外側にいたら…
				{
					// 【巡回モード】
					if (Enemykind[i] == 2)
					{
						skillhatudouTimers[i].reset();
						if (moveDecisionTimers[i].sF() >= 0.5) {
							Enemymovekind[i] = Random(0, 1000);
							moveDecisionTimers[i].restart();
						}
						if (Enemymovekind[i] <= 500 && circles[i].x > 36.0) {
							circles[i].x -= 1.0;
						}
						else if (Enemymovekind[i] > 500 && circles[i].x < (MapWidth * 36 - 36.0)) {
							circles[i].x += 1.0;
						}
					}
				}
			}

			if (Enemykind[i] == 3) {
				if (skillDecisionTimers[i].sF() >= 5.0) {
					Enemymuteki[i] = 100;
					skillDecisionTimers[i].restart();
				}
				// 敵ごとの視認範囲を定義
				const double sightRange = 700.0;

				// 敵の中心座標と、プレイヤーの中心座標を取得
				const Vec2 enemyPos = circles[i].center;
				const Vec2 playerPos = playerRect.center();

				// 敵とプレイヤーの距離を計算
				const double distance = enemyPos.distanceFrom(playerPos);

				// プレイヤーへの方向ベクトルを計算
				const Vec2 direction = (playerPos - enemyPos).normalized();

				// 敵ごとの移動速度を定義
				const double speed = (Enemykind[i] == 2) ? 1.2 : 0.8;

				// --- ２．行動決定フェーズ ---

				if (distance <= sightRange || Canfram[i] == true) // もし、視認範囲の内側にプレイヤーがいたら…
				{
					if (not skillhatudouTimers[i].isRunning())
					{
						// 発射準備！
						tekiframe[i] = { circles[i].center, 10 };
						skillhatudouTimers[i].start(); // タイマー開始！
					}

					// もし、タイマーが動いていて、かつ、発射から3秒未満なら
					if (skillhatudouTimers[i].isRunning() && skillhatudouTimers[i].sF() < 3.0)
					{
						// 弾を動かす
						const Vec2 direction = (playerPos - enemyPos).normalized();
						const double speed = 2.4; // 弾のスピード
						tekiframe[i].center += (direction * speed);
						Canfram[i] = true;
					}
					else // もし、タイマーが3秒以上経過していたら（弾の寿命）
					{
						// 弾を消し、タイマーをリセットして、次の発射準備に入る
						Canfram[i] = false;
						skillhatudouTimers[i].reset();
					}
					circles[i].center += (direction * speed);


				}
				else // もし、視認範囲の外側にいたら…
				{
					// 【巡回モード】
					if (Enemykind[i] == 3)
					{
						skillhatudouTimers[i].reset();
						if (moveDecisionTimers[i].sF() >= 0.5) {
							Enemymovekind[i] = Random(0, 1000);
							moveDecisionTimers[i].restart();
						}
						if (Enemymovekind[i] <= 500 && circles[i].x > 36.0) {
							circles[i].x -= 1.0;
						}
						else if (Enemymovekind[i] > 500 && circles[i].x < (MapWidth * 36 - 36.0)) {
							circles[i].x += 1.0;
						}
					}
				}
			}

		}
		// ▼ プレイヤーとの当たり判定 ▼
		for (int32 i = (circles.size() - 1); i >= 0; --i)
		{
			if (Enemymuteki[i] > 0) {
				--Enemymuteki[i];
			}

			if (playerRect.intersects(circles[i]))
			{

				if (bariaing == false) {
					if (muteki <= 0) {
						if (Enemykind[i] == 1 || Enemykind[i] == 2) {
							result.damageToPlayer += 15;
							Vec2 knockbackDirection = (playerRect.center() - circles[i].center).normalize();
							result.knockback += (knockbackDirection * 10.0);

						}
						if (Enemykind[i] == 3) {
							result.damageToPlayer += 30;
							Vec2 knockbackDirection = (playerRect.center() - circles[i].center).normalize();
							result.knockback += (knockbackDirection * 10.0);

						}
					}
				}
				if (Enemykind[i] == 0) {

					Vec2 knockbackDirection = (playerRect.center() - circles[i].center).normalize();
					result.knockback += (knockbackDirection * 5.0);
				}

			}
			if (bariaing == false) {
				if (Canfram[i] == true && muteki <= 0) {
					if (playerRect.intersects(tekiframe[i])) {
						result.damageToPlayer += 30;
						muteki = 120;
						Canfram[i] == false;
					}
				}
			}

		}


		return result;
	}
	int32 takeDamage(int32 index, int32 damage)
	{

		int32 recoveryAmount = 0;
		EnemyHP[index] -= damage;

		// もし、HPが0以下になったら
		if (EnemyHP[index] <= 0)
		{
			if (Enemykind[index] == 0) {
				recoveryAmount = 50;
				score += 10;
			}
			if (Enemykind[index] == 1) {
				score += 100;
				++Sincount;
				++katacount;
			}
			if (Enemykind[index] == 2) {
				score += 300;
				++mukadecount;
				++Sincount;
			}
			if (Enemykind[index] == 3) {
				score += 10000;
				++mukadecount;
				++Sincount;
				scene = 4;
			}

			// 対応する全てのデータを削除する
			skillhatudouTimers.remove_at(index);
			circles.remove_at(index);
			EnemyHP.remove_at(index);
			Enemykind.remove_at(index);
			Enemymovekind.remove_at(index);
			moveDecisionTimers.remove_at(index);
			Enemymuteki.remove_at(index);
		}
		return recoveryAmount;
	}
	// --- ２つ目の関数：draw ---
	void draw() const
	{
		for (int32 i = 0; i < circles.size(); ++i)
		{
			// i番目の敵の情報を取得
			const auto& circle = circles[i];
			const auto kind = Enemykind[i];
			const auto hp = EnemyHP[i];


			// ★ 敵ごとの最大HPを、ここで定義する（もっと良い方法もあるが、まずはこれで）
			int32 maxHP = 0;
			if (kind == 0) {
				maxHP = 10;
			}
			else if (kind == 1) {
				maxHP = 50;
			}
			else if (kind == 2) {
				maxHP = 150;
			}
			else if (kind == 3) {
				maxHP = 1000;
			}

			// --- １．敵本体の描画 ---
			if (kind == 1)
			{
				ari.resized(circle.r * 2).drawAt(circle.center);
				// --- ２．敵のHPバーの描画 ---

			// HPの割合を計算
				const double hpRatio = static_cast<double>(hp) / maxHP;

				// HPバーの見た目の幅と高さを定義
				const double barWidth = circle.r * 2.5; // 円の直径の1.25倍の幅
				const double barHeight = 5.0; // 5ピクセルの高さ

				// HPバーの位置を、敵の頭上に設定
				const Vec2 barPos = { (circle.center.x - barWidth / 2), (circle.y - circle.r - barHeight - 3) };

				// 背景（黒）を描画
				RectF{ barPos, barWidth, barHeight }.draw(Palette::Black);

				// 残りHP（赤）を上から描画
				RectF{ barPos, (barWidth * hpRatio), barHeight }.draw(Palette::Red);
			}
			if (kind == 2)
			{

				mukade.resized(circle.r * 2).drawAt(circle.center);
				if (Canfram[i] == true) {
					enyfram.resized(tekiframe[i].r * 2).draw(tekiframe[i].center);
				}
				
				// --- ２．敵のHPバーの描画 ---

			// HPの割合を計算
				const double hpRatio = static_cast<double>(hp) / maxHP;

				// HPバーの見た目の幅と高さを定義
				const double barWidth = circle.r * 2.5; // 円の直径の1.25倍の幅
				const double barHeight = 5.0; // 5ピクセルの高さ

				// HPバーの位置を、敵の頭上に設定
				const Vec2 barPos = { (circle.center.x - barWidth / 2), (circle.y - circle.r - barHeight - 3) };

				// 背景（黒）を描画
				RectF{ barPos, barWidth, barHeight }.draw(Palette::Black);

				// 残りHP（赤）を上から描画
				RectF{ barPos, (barWidth * hpRatio), barHeight }.draw(Palette::Red);
			}
			if (kind == 3) {

				boss.resized(circle.r*2).drawAt(circle.center);
				if (Canfram[i] == true) {
					enyfram.resized(tekiframe[i].r * 2).draw(tekiframe[i].center);
				}
				
				// --- ２．敵のHPバーの描画 ---

		// HPの割合を計算
				const double hpRatio = static_cast<double>(hp) / maxHP;

				// HPバーの見た目の幅と高さを定義
				const double barWidth = circle.r * 2.5; // 円の直径の1.25倍の幅
				const double barHeight = 5.0; // 5ピクセルの高さ

				// HPバーの位置を、敵の頭上に設定
				const Vec2 barPos = { (circle.center.x - barWidth / 2), (circle.y - circle.r - barHeight - 3) };

				// 背景（黒）を描画
				RectF{ barPos, barWidth, barHeight }.draw(Palette::Black);

				// 残りHP（赤）を上から描画
				RectF{ barPos, (barWidth * hpRatio), barHeight }.draw(Palette::Red);
			}
			if (Enemymuteki[i] > 0) {
				enbaria.resized(circle.r * 3).draw(circle.x - circle.r * 1.5, circle.y - circle.r * 1.5);
			}
			//imomusi.resized(rect.size).draw(rect.pos);
			if (kind == 0) {
				esa01.resized(circle.r * 2).draw(circle.center);
			}



		}
	}
};
void Main()
{
	const Audio bgm{ Audio::Stream, U"example/sound/My Song.m4a", Loop::Yes };
	const Audio bossbgm{ Audio::Stream, U"example/sound/ぼす.m4a", Loop::Yes };
	const Audio damage{ Audio::Stream, U"example/sound/ダメージ.wav" };
	const Audio des{ Audio::Stream,U"example/sound/しんでもた.m4a" };
	const Font font{ FontMethod::MSDF, 48, Typeface::Bold };
	FontAsset::Register(U"Emoji", 30, Typeface::ColorEmoji);
	Window::Resize(500, 500);
	Camera2D camera{ Vec2{ 500, 200 }, 1.0 };
	const Texture kusa{ U"example/image/chip01.png" };
	const Texture kabe{ U"example/image/chip2.png" };
	const Texture gametitle{ U"example/image/start.png" };
	const Texture gameover{ U"example/image/gameover.png" };
	const Texture restrat{ U"example/image/restrat.png" };

	Player player;
	Enemy enemy;
	int32 backScene = 0;
	int32 tim;
	int32 totalscore = 0;
	int32 rizalto = 0;

	Stopwatch sceneTimer;



	double bgmVolume = 0.3; // 初期音量は 100%


	// ★ スライダーのツマミをドラッグ中かどうか
	bool isDragging = false;
	


	while (System::Update())
	{
		
		bgm.setVolume(bgmVolume);

		if(mapdata == 3){
			bossbgm.setVolume(bgmVolume);
		}



		if (KeyTab.down() && scene != 2) {
			backScene = scene;
			scene = 2;

		}
		else if (KeyTab.down() && scene == 2) {
			scene = backScene;
			backScene = 0;
		}

		if (muteki < 0) muteki = 0;

		switch (scene)
		{



		case 0:
			gametitle.resized(500, 500).draw();
			if (Button(Rect{ 80, 230, 300, 50 }, font, U"ゲームスタート"))
			{
				scene = 1;
				
			}

			break;
			{
		case 1:
			if (not bgm.isPlaying())
			{
				bgm.play();
				bgm.fadeVolume(0.3, 0s);
			}
			// --- プレイヤーの状態を、初期値にリセット ---
			player.rect.setPos(400, 530);
			player.rect.w = 30;
			player.rect.h = 10;
			player.playerHPMax = 100;
			player.playerHP = player.playerHPMax;
			player.isAttacking = false;
			player.isAiming = false;

			// attackTimer をリスタートさせる！
			player.attackTimer.restart();

			player.hitEnemies.clear();

			// --- 敵の状態も、全てリセットする！ ---
			enemy.circles.clear();
			enemy.EnemyHP.clear();
			enemy.Enemykind.clear();
			enemy.Enemymovekind.clear();
			enemy.moveDecisionTimers.clear();
			enemy.Enemymuteki.clear();
			enemy.skillhatudouTimers.clear();
			enemy.tekiframe.clear();

			muteki = 0;
			score = 0;
			Sincount = 0;
			mapdata = 1;
			katacount = 0;
			mukadecount = 0;
			totalscore = 0;
			rizalto = 0;

			scene = 5;
			player.playerbiger = 0;
			player.outerRadius = 0;
			break;
			}

			
		case 2:
		{
			{
			const RectF sliderRail{ 200, 100, 250, 6 };

			// ★★★ ここで、ツマミの「現在のX座標」を、bgmVolume から計算する！ ★★★
			const double knobX = (sliderRail.x + (sliderRail.w * bgmVolume));
			const Circle sliderKnob{ knobX, sliderRail.center().y, 12 };


			// --- ２．入力処理 ---

			// leftClicked の判定は、再計算された sliderKnob で行う
			if (sliderKnob.leftClicked())
			{
				isDragging = true;
			}
			if (MouseL.up())
			{
				isDragging = false;

			}

			if (isDragging)
			{
				Cursor::RequestStyle(CursorStyle::Hand);
				const double mouseX = Clamp(Cursor::PosF().x, sliderRail.x, sliderRail.rightX());
				const double ratio = (mouseX - sliderRail.x) / sliderRail.w;

				// ★ ここで、音量データ（bgmVolume）を更新する
				bgmVolume = ratio;
			}


			// --- ３．描画処理 ---



			// レールを描画
			sliderRail.draw(Palette::Gray);

			// ★ 再計算された、最新の位置のツマミを描画する
			sliderKnob.draw(Palette::Orange);
			sliderKnob.drawFrame(2, Palette::White);
		}


		


		font(U"BGM音量").drawAt(30, 100, 100, Palette::White);
		//font(U"SE音量").drawAt(30, 100, 200, Palette::White);



		// ツマミを描画


		// (戻るボタンなど)
		if (Button(Rect{ 250, 430, 200, 50 }, font, U"戻る"))
		{
			scene = backScene;
			backScene = 0;
		}




		if (Button(Rect{ 30, 430, 200, 50 }, font, U"ホームへ"))
		{

			player.rect.setPos(400, 530);
			player.attackTimer.restart();
			enemy.mapkyara = 0;

			player.isAttacking = false;
			player.isAiming = false;

			player.hitEnemies.clear();

			enemy.circles.clear();
			enemy.EnemyHP.clear();
			enemy.Enemykind.clear();
			enemy.Enemymovekind.clear();
			enemy.moveDecisionTimers.clear();
			enemy.Enemymuteki.clear();
			enemy.skillhatudouTimers.clear();
			enemy.tekiframe.clear();
			enemy.Canfram.clear();

			muteki = 0;
			scene = 5;

		}
		break;
			}

		case 3:
		{
			if (not bgm.isPlaying())
			{
				bgm.play();
				bgm.fadeVolume(0.1, 0s);
			}
			if (not bossbgm.isPlaying() && mapdata == 3)
			{
				
				bossbgm.play();
				bossbgm.fadeVolume(0.1, 0s);
			}

			if (mapdata == 3) {
				bgm.stop();
			}
			const double deltaTime = Scene::DeltaTime();

			// ==========================================================
			// ▼▼▼ １．情報収集 ＆ 状態計算フェーズ ▼▼▼
			// ==========================================================

			Vec2 cursorPos_world;
			{
				const auto t = camera.createTransformer();
				cursorPos_world = Cursor::PosF();
			}
			const Vec2 playerPos_world = player.rect.center();

			const double maxRange = 50.0;
			const double distance = playerPos_world.distanceFrom(cursorPos_world);
			Vec2 aimPos_world;

			aimPos_world = cursorPos_world;




			// ==========================================================
			// ▼▼▼ ２．更新処理フェーズ ▼▼▼
			// ==========================================================




			player.update(deltaTime, aimPos_world);

			EnemyAttackResult attackResult = enemy.update(deltaTime, player.rect); // ← 敵からプレイヤーへの当たり判定

			// ここが、プレイヤーから敵への当たり判定 
			if (player.isAttacking)
			{
				for (int32 i = (enemy.circles.size() - 1); i >= 0; --i)
				{
					if (enemy.Enemymuteki[i] <= 0) {
						if (player.attackHitbox.intersects(enemy.circles[i]) && (not player.hitEnemies.includes(i)))
						{
							// 敵に「i番目の君、100ダメージ受けろ」と命令する
							const int32 recovery = enemy.takeDamage(i, 100);

							player.hitEnemies << i;
							player.playerHP += recovery;
							if (player.playerHP > 100) {
								player.playerHP = player.playerHPMax;

							}
						}
					}


				}
			}

			for (int32 i = (enemy.circles.size() - 1); i >= 0; --i)
			{
				if (enemy.Enemymuteki[i] <= 0) {
					if (enemy.Enemykind[i] == 0)
					{
						// …そして、プレイヤー本体と接触していたら
						if (player.rect.intersects(enemy.circles[i]))
						{

							const int32 recovery = enemy.takeDamage(i, 999);

							// 餌食べ
							player.playerHP += recovery;
							if (player.playerHP > player.playerHPMax) {
								player.playerHP = player.playerHPMax;
							}

							// (continue は、forループの次の周回にジャンプする命令)
							continue;
						}
					}
					if (bariaing == false) {
						if ((enemy.Enemykind[i] == 1 || enemy.Enemykind[i] == 2 || enemy.Enemykind[i] == 3) && muteki <= 0) {
							if (player.rect.intersects(enemy.circles[i])) {

								muteki = 100;
								damage.playOneShot();
								enemy.takeDamage(i, 10);
							}

						}
					}

				}


			}


			// player.bullets 配列を逆順ループで回す（弾を消す可能性があるため）
			for (int32 i = (player.bullets.size() - 1); i >= 0; --i)
			{
				bool isHit = false; // この弾が、何かにヒットしたか

				// enemy.circles 配列を逆順ループで回す
				for (int32 j = (enemy.circles.size() - 1); j >= 0; --j)
				{
					// i番目の弾と、j番目の敵が、衝突したら
					if (player.bullets[i].shape.intersects(enemy.circles[j]))
					{
						enemy.takeDamage(j, 50); // ダメージを与える
						isHit = true; // ヒットした！
						break; // 内側のループを抜ける（一つの弾は、一体の敵にしか当たらない）
					}
				}

				// もし、この弾が何かにヒットしていたら
				if (isHit)
				{
					// その弾を、配列から削除する
					player.bullets.remove_at(i);
				}
			}

			player.rect.moveBy(attackResult.knockback);
			player.playerHP -= attackResult.damageToPlayer;
			camera.setCenter(player.rect.center());

			// ==========================================================
			// ▼▼▼ ３．描画処理フェーズ ▼▼▼
			// ==========================================================

			// --- ワールド座標系の描画 ---
			{
				const auto t_draw = camera.createTransformer();


				camera.update();



				// マップ
				//
				for (int32 y = 0; y < MapHeight; ++y) {
					for (int32 x = 0; x < MapWidth; ++x) {
						if (mapdata == 1) {
							if (csv1[y][x] == csvExample[0][0]) {
								kusa.draw(x * 36, y * 36);
							}
							else if (csv1[y][x] == csvExample[0][1]) {
								kabe.resized(36).draw(x * 36, y * 36);
							}
						}
						if (mapdata == 2 || mapdata == 3) {
							if (csv2[y][x] == csvExample[0][0]) {
								kusa.draw(x * 36, y * 36);
							}
							else if (csv2[y][x] == csvExample[0][1]) {
								kabe.resized(36).draw(x * 36, y * 36);
							}
						}

					}
				}

				enemy.draw();
				player.draw();

				// ポインター（照準の円）もワールド座標に属するので、ここで描画
				Circle{ aimPos_world, 10 }.draw(ColorF{ 1.0, 1.0, 1.0, 0.2 });
			}

			{
				const double hpRatio = static_cast<double>(player.playerHP) / player.playerHPMax;
				const double maxBarWidth = 200.0;
				const double currentBarWidth = maxBarWidth * hpRatio;
				RectF{ 10, 10, maxBarWidth, 20 }.draw(Palette::Black);
				RectF{ 10, 10, currentBarWidth, 20 }.draw(Palette::Green);
				//font(player.playerHP+U"/"+ player.playerHPMax).draw(40,100,100 , ColorF{ 0.1,0.0,1.0 });

				// ここからが、新しい「四角い」クールダウンゲージ 
				{
					// --- １．クールダウンの進捗率を計算（これは同じ） ---
					const double cooldownRatio = Clamp(player.attackTimer.sF() / player.attackCooldown, 0.0, 1.0);

					// --- ２．ゲージの見た目を定義 ---
					const double gaugeWidth = 40.0;
					const double gaugeHeight = 100.0;
					const Vec2 gaugeBottomLeft = { 30, Scene::Height() - 30 };

					// --- ３．ゲージの「背景」となる矩形を計算し、描画 ---
					const RectF backgroundRect{ Arg::bottomLeft(gaugeBottomLeft), gaugeWidth, gaugeHeight };
					backgroundRect.draw(ColorF{ 0.3, 0.3, 0.3, 0.8 });
					backgroundRect.drawFrame(2, Palette::Gray);

					// --- ４．ゲージの「中身」となる矩形を計算し、描画 ---

					// 中身の高さを、進捗率に応じて計算
					const double contentHeight = gaugeHeight * cooldownRatio;

					// 中身の矩形を、同じく左下の座標を基準に生成
					const RectF contentRect{ Arg::bottomLeft(gaugeBottomLeft), gaugeWidth, contentHeight };
					contentRect.draw(Palette::Yellow);

					// もし、クールダウンが終わっていたら、枠を白く光らせる
					if (cooldownRatio >= 1.0)
					{
						backgroundRect.drawFrame(2, 0, Palette::White);
					}
				}
				{
					if (katacount >= player.katasinka) {
						// --- １．クールダウンの進捗率を計算（これは同じ） ---
						const double cooldownRatio = Clamp(player.bariaTimer.sF() / 8.0, 0.0, 1.0);

						// --- ２．ゲージの見た目を定義 ---
						const double gaugeWidth = 40.0;
						const double gaugeHeight = 100.0;
						const Vec2 gaugeBottomLeft = { 100, Scene::Height() - 30 };

						// --- ３．ゲージの「背景」となる矩形を計算し、描画 ---
						const RectF backgroundRect{ Arg::bottomLeft(gaugeBottomLeft), gaugeWidth, gaugeHeight };
						backgroundRect.draw(ColorF{ 0.3, 0.3, 0.3, 0.8 });
						backgroundRect.drawFrame(2, Palette::Gray);

						// --- ４．ゲージの「中身」となる矩形を計算し、描画 ---

						// 中身の高さを、進捗率に応じて計算
						const double contentHeight = gaugeHeight * cooldownRatio;

						// 中身の矩形を、同じく左下の座標を基準に生成
						const RectF contentRect{ Arg::bottomLeft(gaugeBottomLeft), gaugeWidth, contentHeight };
						contentRect.draw(Palette::Yellow);

						// もし、クールダウンが終わっていたら、枠を白く光らせる
						if (cooldownRatio >= 1.0)
						{
							backgroundRect.drawFrame(2, 0, Palette::White);
						}
					}

				}
				{
					if (mukadecount >= player.katasinka) {
						// --- １．クールダウンの進捗率を計算（これは同じ） ---
						const double cooldownRatio = Clamp(player.bulletCooldown.sF() / 1.0, 0.0, 1.0);

						// --- ２．ゲージの見た目を定義 ---
						const double gaugeWidth = 40.0;
						const double gaugeHeight = 100.0;
						const Vec2 gaugeBottomLeft = { 170, Scene::Height() - 30 };

						// --- ３．ゲージの「背景」となる矩形を計算し、描画 ---
						const RectF backgroundRect{ Arg::bottomLeft(gaugeBottomLeft), gaugeWidth, gaugeHeight };
						backgroundRect.draw(ColorF{ 0.3, 0.3, 0.3, 0.8 });
						backgroundRect.drawFrame(2, Palette::Gray);

						// --- ４．ゲージの「中身」となる矩形を計算し、描画 ---

						// 中身の高さを、進捗率に応じて計算
						const double contentHeight = gaugeHeight * cooldownRatio;

						// 中身の矩形を、同じく左下の座標を基準に生成
						const RectF contentRect{ Arg::bottomLeft(gaugeBottomLeft), gaugeWidth, contentHeight };
						contentRect.draw(Palette::Yellow);

						// もし、クールダウンが終わっていたら、枠を白く光らせる
						if (cooldownRatio >= 1.0)
						{
							backgroundRect.drawFrame(2, 0, Palette::White);
						}
					}

				}
				font(U"Score: {}"_fmt(score)).draw(40, Vec2{ 40, 40 }, ColorF{ 0.1,0.0,1.0 });
				font(U"Z").draw(40, Vec2{ 38, 380 }, ColorF{ 0.1,0.0,1.0 });
				if (katacount >= player.katasinka) {
					font(U"X").draw(40, Vec2{ 108, 380 }, ColorF{ 0.1,0.0,1.0 });
				}
				if (mukadecount >= player.katasinka) {
					font(U"C").draw(40, Vec2{ 178, 380 }, ColorF{ 0.1,0.0,1.0 });
				}
				if (Button(Rect{ 420, 30,100, 30 }, font, U"設定"))
				{
					backScene = scene;
					scene = 2;
				}

			}

			if (player.playerHP <= 0) {
				scene = 7;
			}
		}
			break;
		case 4:
		{
			bossbgm.stop();
			if (not bgm.isPlaying())
			{
				bgm.play();
				bgm.fadeVolume(0.1, 0s);
			}
			sceneTimer.start();


			restrat.resized(500, 500).draw();
			for (int32 i = 0; i < 5; ++i) {
				if (score != 0 && rizalto == 0) {
					--score;
					++totalscore;
					font(U"Score:").draw(40, Vec2{ 138, 100 }, ColorF{ 0.1,0.0,1.0 });
					font(score).draw(40, Vec2{ 338, 100 }, ColorF{ 0.1,0.0,1.0 });
				}
				else rizalto = 1;
				if (rizalto == 1) {
					font(U"Sin:").draw(40, Vec2{ 138, 100 }, ColorF{ 0.1,0.0,1.0 });
					font(Sincount).draw(40, Vec2{ 338, 100 }, ColorF{ 0.1,0.0,1.0 });

					if (Sincount == 0) {
						rizalto = 2;
					}

					if (Sincount != 0 && sceneTimer.sF() >= 0.5) {

						--Sincount;
						totalscore += 100;
						sceneTimer.restart();
					}

				}

			}


			font(U"あなたの罪: ").draw(30, Vec2{ 130, 40 }, ColorF{ 0.1,0.0,1.0 });
			font(totalscore).draw(40, Vec2{ 350, 40 }, ColorF{ 0.1,0.0,1.0 });
			//font(U"Score: {}"_fmt(score)).draw(40, Vec2{ 40, 40 }, ColorF{ 0.1,0.0,1.0 });

			if (Button(Rect{ 180, 280, 300, 80 }, font, U"リスタート"))
			{
				scene = 1;
			}
		}
			break;
		case 5://ホーム
		{
			font(U"操作説明").draw(40, Vec2{ 38, 10 }, ColorF{ 0.1,0.0,1.0 });
			font(U"WASD で　移動だ！").draw(40, Vec2{ 38, 100 }, ColorF{ 1.0,0.0,1.0 });
			font(U"Tabで設定").draw(40, Vec2{ 38, 150 }, ColorF{ 0.5,0.5,1.0 });
			font(U"まずはマップを選択して").draw(40, Vec2{ 38, 250 }, ColorF{ 1.0,1.0,1.0 });
			font(U"敵を食べて強くなろう！").draw(40, Vec2{ 38, 320 }, ColorF{ 1.0,1.0,1.0 });
			if (Button(Rect{ 80, 400, 300, 50 }, font, U"stage選択"))
			{
				scene = 6;
			}
		}
			break;
		case 6://マップ選択画面
		{
			enemy.ari.resized(50, 50).draw(40, 50);
			font(U"同じ敵を10体倒せば進化できるぞ！").draw(20, Vec2{ 38, 380 }, ColorF{ 0.1,0.0,1.0 });
			font(U"進化すれば次のステージに！").draw(20, Vec2{ 38, 420 }, ColorF{ 0.1,0.0,1.0 });
			if (Button(Rect{ 20, 100, 100, 50 }, font, U"map1"))
			{
				mapdata = 1;
				scene = 3;
				System::Sleep(1s);
			}
			if (katacount >= 10) {
				enemy.mukade.resized(50, 50).draw(170, 50);
				if (Button(Rect{ 150, 100, 100, 50 }, font, U"map2"))
				{
					mapdata = 2;
					scene = 3;
					System::Sleep(1s);
				}
			}
			else font(U"?").draw(100, Vec2{ 180, 50 }, ColorF{ 0.1,1.0,1.0 });

			if (mukadecount >= 10) {
				enemy.boss.resized(50, 50).draw(340, 50);
				if (Button(Rect{ 320, 100, 100, 50 }, font, U"map3"))
				{
					mapdata = 3;
					scene = 3;
					System::Sleep(1s);
				}
			}
			else font(U"?").draw(100, Vec2{ 320, 50 }, ColorF{ 0.1,1.0,1.0 });

		}
			break;
			


		case 7://リザルト画面
		{
			if (sceneTimer.sF() == 0.0) {
				des.playOneShot();
			}

			sceneTimer.start();
			gameover.resized(500, 500).draw();
			tim = 3 - sceneTimer.sF();
			font(U"リザルトまで").draw(40, Vec2{ 150, 50 }, ColorF{ 0.1,0.0,1.0 });
			font(tim).draw(40, Vec2{ 400, 50 }, ColorF{ 0.0,0.0,0.0 });
			if (sceneTimer.sF() >= 3.0) {
				sceneTimer.reset();
				scene = 4;
			}

		}
				break;
			case 8:
				break;
		}


	}
}
