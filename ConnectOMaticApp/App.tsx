import React, {useState} from 'react';
import {Button, Text, View} from 'react-native';
import axios from 'axios';

const API_BASE_URL = 'http://192.168.0.107';

const App = () => {
  const [pins, setPins] = useState<any>({
    D1: false,
    D2: false,
    D3: false,
    D4: false,
  });

  const handlePinToggle = async (pin: string) => {
    try {
      const response = await axios.get(
        `${API_BASE_URL}/${pins[pin] ? 'off' : 'on'}?pin=${pin}`,
      );
      if (response.data === 'SUCCESS') {
        setPins((prevpins: any) => ({
          ...prevpins,
          [pin]: !prevpins[pin],
        }));
      }
    } catch (error) {
      console.error('Error toggling pin:', error);
    }
  };

  return (
    <View>
      <Text nativeID="formLabel">ConnectOMatic</Text>
      {Object.keys(pins).map(pin => (
        <View key={pin}>
          <Text>{pin}:</Text>
          <Button
            onPress={() => handlePinToggle(pin)}
            title={pins[pin] ? 'Turn Off' : 'Turn On'}
          />
        </View>
      ))}
    </View>
  );
};
export default App;
