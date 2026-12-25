import { createSignal } from "solid-js";
import { mount } from "@pocketjs/framework";
import { Screen, Text, View } from "@pocketjs/framework/components";

function Demo() {
  const [count, setCount] = createSignal(0);
  const [last, setLast] = createSignal("none");
  const tap = (name: string) => {
    setCount((value) => value + 1);
    setLast(name);
  };

  return (
    <Screen class="relative flex-col items-center bg-slate-950 p-6 gap-5">
      <Text class="text-3xl text-cyan-300 font-bold">PocketJS</Text>
      <Text class="text-lg text-white">Edgi-Talk / RT-Thread</Text>
      <Text class="text-sm text-slate-400">Touch interaction example</Text>

      <View class="flex-row gap-3">
        <View focusable onPress={() => tap("A")} class="items-center justify-center w-[120] h-[110] rounded-xl bg-blue-600 focus:bg-blue-400 active:bg-blue-300">
          <Text class="text-2xl text-white font-bold">A</Text>
          <Text class="text-xs text-blue-100">tap me</Text>
        </View>
        <View focusable onPress={() => tap("B")} class="items-center justify-center w-[120] h-[110] rounded-xl bg-emerald-600 focus:bg-emerald-400 active:bg-emerald-300">
          <Text class="text-2xl text-white font-bold">B</Text>
          <Text class="text-xs text-emerald-100">tap me</Text>
        </View>
        <View focusable onPress={() => tap("C")} class="items-center justify-center w-[120] h-[110] rounded-xl bg-amber-600 focus:bg-amber-400 active:bg-amber-300">
          <Text class="text-2xl text-white font-bold">C</Text>
          <Text class="text-xs text-amber-100">tap me</Text>
        </View>
      </View>

      <Text class="text-xl text-white">Taps: {count()}</Text>
      <Text class="text-sm text-slate-300">Last: {last()}</Text>
      <Text class="absolute bottom-[24] text-xs text-emerald-300">Touch input enabled</Text>
    </Screen>
  );
}

mount(Demo);
