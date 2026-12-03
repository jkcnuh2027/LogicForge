-- Original example: a combinational two-input selector with two outputs.
entity selector is port (left, right, choose: in bit; selected, inverted: out bit);
end selector;
architecture rtl of selector is
begin
  process(left, right, choose)
  begin
    if choose = '1' then
      selected <= right;
      inverted <= not right;
    else
      selected <= left;
      inverted <= not left;
    end if;
  end process;
end rtl;
