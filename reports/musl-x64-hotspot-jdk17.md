---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-11-30 08:14:48 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 40 |
| CPU Cores (end) | 42 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 104 |
| Sample Rate | 1.73/sec |
| Health Score | 108% |
| Threads | 8 |
| Allocations | 76 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 6 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (3 unique values: 40-68 cores)</summary>

```
1796044164 40
1796044169 40
1796044174 40
1796044179 40
1796044184 40
1796044189 40
1796044194 40
1796044199 40
1796044204 40
1796044209 68
1796044214 68
1796044219 42
1796044224 42
1796044229 42
1796044234 42
1796044239 42
1796044244 42
1796044249 42
1796044254 42
1796044259 42
```
</details>

---

